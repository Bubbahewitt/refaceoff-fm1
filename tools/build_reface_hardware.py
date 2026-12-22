"""Build and validate an FM-1 hardware package offline. No USB access."""
import os
import sys
import hashlib
import json
sys.dont_write_bytecode = True
import build_face_off as face
import fm1_install
fw = face.fw

def main():
    for key in list(os.environ):
        if key.startswith('FELUCCA_') or key in ('NVOICE','CPATH','C_INCLUDE_PATH'):
            del os.environ[key]
    os.environ.update(FELUCCA_OTA='1',FELUCCA_FLASH='1',FELUCCA_OTA_DRYRUN='0')
    if face.check_headers():
        raise SystemExit('Generate headers first')
    face.configure()
    fw.PRODUCT='FM-1_952'
    errors=fw.mmio_check()
    if errors:
        raise SystemExit(errors)
    ota=fw.build_loader()
    img,syms,dis,rt=fw.build_app()
    errors,notes=fw.check(img,syms,dis,rt)
    if errors:
        raise SystemExit(errors)
    pack=fw.fm1pkg_make
    raw=pack.ufw(pack.flash_image(img,pack.KEY),ota,fw.PRODUCT)
    name=f'ReFACE-OFF-{face.VERSION}-HARDWARE.fwsc'
    candidate=fw.OUT/name
    candidate.write_bytes(raw)
    product,_=fm1_install.load_package(candidate,False)
    if product!=fw.PRODUCT or not ota:
        raise SystemExit('Invalid identity or loader')
    face.DIST.mkdir(exist_ok=True)
    (face.DIST/name).write_bytes(raw)
    manifest=dict(version=fw.VERSION,product=product,package=name,package_sha256=hashlib.sha256(raw).hexdigest(),
        application_bytes=len(img),free_application_bytes=fw.APP_SLOT-len(img),loader_bytes=len(ota),
        checks=notes,sdk_sha256=fw.SDK_SHA256)
    (face.DIST/'hardware-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(manifest)
if __name__=='__main__':
    main()
