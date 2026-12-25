import csv
import os
import sys
import weasyprint

week = sys.argv[1]
name = "hafta%s_rapor" % week if week.isdigit() else week
folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), name)
names = {"tek-sabah-test": "Tek kavşak", "koridor-sabah-test": "Koridor (3 kavşak)", "izgara-sabah-test": "3×3 ızgara (9 kavşak)", "kasaba-sabah-test": "Kasaba (5 kavşak)*"}
labels = {"Sabit zamanli 20/20 sn": "Sabit zamanlı 20/20 sn", "Webster": "Webster", "Q-learning": "Q-learning", "DQN": "DQN"}


def number(value, decimals=1):
    return ("%." + str(decimals) + "f") % float(value)


def resultrows():
    rows = list(csv.DictReader(open(os.path.join(folder, "results.csv"))))
    if not rows:
        return ""
    html = ""
    for scenario in names:
        group = [r for r in rows if r["scenario"] == scenario]
        for i, r in enumerate(group):
            html += "<tr>"
            if i == 0:
                html += '<td rowspan="%d">%s</td>' % (len(group), names[scenario])
            html += "<td>%s</td>" % labels[r["controller"]]
            html += '<td class="num">%s (%s)</td>' % (number(r["wait_mean"]).replace(".", ","), number(r["wait_sd"]).replace(".", ","))
            html += '<td class="num">%s (%s)</td>' % (number(r["travel_mean"]).replace(".", ","), number(r["travel_sd"]).replace(".", ","))
            html += '<td class="num">%s / %s</td>' % (r["finished"], r["n"])
            html += '<td class="num">%s</td>' % r["collisions"]
            html += "</tr>\n"
    return html


def figure(image, caption):
    if not os.path.exists(os.path.join(folder, image)):
        return ""
    return '<figure><img src="%s"></figure>\n<p class="caption">%s</p>\n' % (image, caption)


text = open(os.path.join(folder, "_head.html")).read().replace("</style>", "tr { break-inside: avoid; }\n</style>") + open(os.path.join(folder, "_body.html")).read()
if "<!--TABLE4-->" in text:
    text = text.replace("<!--TABLE4-->", resultrows())
def figurepair(images):
    html = '<div style="display:flex; gap:8pt; break-inside:avoid; margin-top:6pt">'
    for image, caption in images:
        html += '<div style="flex:1"><img src="%s" style="width:100%%; border:0.75pt solid #999"><p class="caption">%s</p></div>' % (image, caption)
    return html + "</div>\n"


def readlist(name):
    path = os.path.join(folder, name)
    if not os.path.exists(path):
        return []
    return [line.strip().split("|", 1) for line in open(path) if "|" in line]


screens = [item for item in readlist("screenshots.txt") if os.path.exists(os.path.join(folder, item[0]))]
text = text.replace("<!--SCREENSHOTS-->", "".join(figurepair(screens[i:i + 2]) for i in range(0, len(screens), 2)))
text = text.replace("<!--CHARTS-->", "".join(figure(image, caption) for image, caption in readlist("charts.txt")))
base = "hafta%s_proje_raporu" % week if week.isdigit() else week
output = os.path.join(folder, base + ".html")
open(output, "w").write(text)
weasyprint.HTML(output).write_pdf(os.path.join(folder, base + ".pdf"))
print("ok", output)
