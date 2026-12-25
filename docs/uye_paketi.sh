#!/bin/sh
# Kullanım (depo kökünde): sh docs/uye_paketi.sh abdulkadir
# Üyenin dosyalarını, aynı klasör yapısıyla bir zip içine koyar (_paketler/<uye>.zip).
cd "$(dirname "$0")/.." || exit 1
uye="$1"
case "$uye" in hasan|abdulkadir|semih) ;; *) echo "Kullanım: sh docs/uye_paketi.sh hasan|abdulkadir|semih"; exit 1;; esac
mkdir -p _paketler
dosyalar=$(tr -d '\r' < docs/katki_dosyalari.txt | grep "^$uye|" | cut -d'|' -f4 | tr '\n' ' ')
zip -r -q "_paketler/$uye.zip" $dosyalar docs/katki_dosyalari.txt docs/katki_yukle.sh docs/KATKI_VE_GOREV_DAGILIMI.md docs/GITHUB_KILAVUZ.md
echo "Hazır: _paketler/$uye.zip"
