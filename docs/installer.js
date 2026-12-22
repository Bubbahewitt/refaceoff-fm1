// SPDX-License-Identifier: GPL-3.0-only
import { PACKAGE, PRODUCT, checkedImage } from "./fm1pkg.js";
import { Updater } from "./fm1ota.js";

const byId = id => document.getElementById(id);
const connect = byId("connect"), install = byId("install"), cancel = byId("cancel");
const panel = byId("panel"), progress = byId("meter");
const warning = byId("detail").textContent;
const keepOpen = "Keep the FM-1 powered and connected. Leave this tab open until the reboot is verified.";
let access, updater, device, image, writing = false;

const pads = document.querySelectorAll(".pads button");
let lastBoot = -Infinity;
const quote = "I can eat a peach for hours";
pads.forEach((pad, index) => {
  pad.addEventListener("click", () => {
    const now = performance.now();
    const peach = index === 0 && now - lastBoot < 450;
    lastBoot = index === 0 && !peach ? now : -Infinity;
    byId("screen").textContent = peach ? quote : "";
    pads.forEach(other => other.setAttribute("aria-pressed", String(other === pad)));
    byId("screen").style.background = index === 6
      ? 'url("images/tape.png") center / cover'
      : 'url("images/station.png") ' + (index % 3) * 50 + '% ' + (index < 3 ? 0 : 100) + '% / 300% 200%';
    byId("screen").setAttribute("aria-label", peach ? quote : pad.dataset.name);
    byId("caption").textContent = peach ? "🍑  Hidden track  ·  60 min+" : pad.dataset.name + " · FM-1 preview";
  });
});

function display(state, status, detail) {
  panel.dataset.state = state;
  byId("status").textContent = status;
  byId("detail").textContent = detail;
  progress.hidden = !writing;
  connect.hidden = !["idle", "error"].includes(state);
  connect.disabled = connect.hidden;
  connect.textContent = state === "error" ? "Connect again" : "Connect FM-1";
  install.hidden = cancel.hidden = state !== "ready";
}

function reset() {
  if (access) access.onstatechange = null;
  updater?.release();
  device = image = updater = access = null;
  writing = false;
}

function failed(error) {
  const denied = ["NotAllowedError", "SecurityError"].includes(error.name);
  const title = writing ? "Install unconfirmed" : "Connection stopped";
  reset();
  display("error", denied ? "MIDI access blocked" : title, denied
    ? "Allow MIDI and system exclusive messages in Chrome’s site settings. Then try again."
    : error.message);
  connect.focus({ preventScroll: true });
}

function checkPorts() {
  if (writing || !device) return;
  if (device.input.state !== "connected" || device.output.state !== "connected") {
    failed(new Error("The FM-1 disconnected. Check your USB cable and connect again."));
  }
}

async function download() {
  let bytes;
  try {
    const response = await fetch("./firmware/" + PACKAGE, {
      cache: "no-store", mode: "same-origin", redirect: "error", signal: AbortSignal.timeout(30000)
    });
    if (!response.ok) throw new Error();
    bytes = new Uint8Array(await response.arrayBuffer());
  } catch {
    throw new Error("Could not download the hardware file. Check your internet connection and try again.");
  }
  return checkedImage(bytes);
}

connect.addEventListener("click", async () => {
  if (connect.disabled) return;
  display("busy", "Requesting MIDI access", "Allow Chrome to use MIDI devices and system exclusive messages.");
  try {
    access = await navigator.requestMIDIAccess({ sysex: true });
    updater = new Updater(access);
    display("busy", "Checking FM-1", "Looking for one compatible device over USB MIDI.");
    const found = await updater.inspect();
    display("busy", "Checking hardware file", "Verifying the 0.4.0 download before installation.");
    image = await download();
    device = found;
    access.onstatechange = checkPorts;
    const action = device.resume ? "Resume" : device.id === PRODUCT ? "Reinstall" : "Install";
    install.textContent = action + " 0.4.0";
    display("ready", device.id + " · File verified",
      (device.resume ? "Compatible update mode detected. " :
       device.id === PRODUCT ? "This FM-1 already reports the target ID. " : "") +
      "This will replace the current firmware. " + warning);
    checkPorts();
    if (device) cancel.focus({ preventScroll: true });
  } catch (error) { failed(error); }
});

cancel.addEventListener("click", () => {
  reset();
  display("idle", "Disconnected", warning);
  connect.focus({ preventScroll: true });
});

function step(phase, reads) {
  // Approximate by the typical read count. Reserve the last step for the reboot ID.
  if (phase === "write" && reads > 0) {
    progress.value = Math.min(94, 15 + Math.floor(79 * reads / 1179));
    return;
  }
  if (phase === "prepare" && reads > 0) {
    progress.value = Math.min(10, 2 + Math.floor(8 * reads / 74));
    return;
  }
  const stages = {
    prepare: [2, "Preparing update"],
    loader: [12, "Waiting for update mode"],
    write: [15, "Writing firmware"],
    reboot: [96, "Checking reboot"]
  };
  const [value, label] = stages[phase];
  progress.value = value;
  display("busy", label, keepOpen);
}

install.addEventListener("click", async () => {
  if (!device || !image || writing) return;
  writing = true;
  progress.value = 0;
  display("busy", "Rechecking FM-1", keepOpen);
  try {
    const id = await updater.install(device, image, step);
    reset();
    display("done", "Installed · " + id, "The FM-1 restarted with (Re)FACE OFF 0.4.0. You can unplug it now. Turn ALGORITHM on HOME to choose an instrument.");
  } catch (error) { failed(error); }
});

window.addEventListener("beforeunload", event => {
  if (writing) {
    event.preventDefault();
    event.returnValue = true;
  }
});

if (!isSecureContext || !navigator.requestMIDIAccess || !crypto.subtle || location.protocol === "file:") {
  display("unsupported", "Web MIDI unavailable", "Open the published installer in desktop Chrome over HTTPS. You can still preview the screens and download the firmware.");
} else {
  connect.disabled = false;
}
