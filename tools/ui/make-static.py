"""Turn the rendered v0.3 design board (DOM saved from the design viewer) into a static page
that render-assets.js can load without the viewer: no scripts, fonts from local files."""
import re, sys

src, dst = sys.argv[1], sys.argv[2]
s = open(src, encoding="utf-8").read()
s = re.sub(r"<script\b[^>]*>.*?</script>", "", s, flags=re.S)
s = re.sub(r"<link\b[^>]*fonts\.(googleapis|gstatic)[^>]*>", "", s)
s = re.sub(r"<base\b[^>]*>", "", s)
fonts = """<style>
@font-face{font-family:'Barlow Condensed';font-weight:500;src:url('BarlowCondensed-Medium.ttf')}
@font-face{font-family:'Barlow Condensed';font-weight:600;src:url('../../Resources/Fonts/BarlowCondensed-SemiBold.ttf')}
@font-face{font-family:'Barlow Condensed';font-weight:700;src:url('../../Resources/Fonts/BarlowCondensed-Bold.ttf')}
html,body{margin:0}
</style>"""
s = s.replace("<head>", "<!DOCTYPE html>\n<head>" if not s.startswith("<html") else "<head>", 1)
s = s.replace("</head>", fonts + "</head>", 1)
if not s.lstrip().lower().startswith("<!doctype"):
    s = "<!DOCTYPE html>\n" + s
open(dst, "w", encoding="utf-8").write(s)
print(len(s))
