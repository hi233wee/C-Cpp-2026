"""把 classes.dex 和 assets/index.html 追加进 aapt2 生成的 APK 骨架。"""
import sys
import zipfile

apk, dex, asset = sys.argv[1:4]
with zipfile.ZipFile(apk, "a", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    z.write(dex, "classes.dex")
    z.write(asset, "assets/index.html")
print("packed:", apk)
