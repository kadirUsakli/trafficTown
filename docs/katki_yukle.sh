#!/bin/sh
# Kullanım (klonladığın deponun kökünde, zip'i depo üzerine açtıktan sonra):
#   sh docs/katki_yukle.sh abdulkadir
# Her görev grubu için ayrı dal açar ve KENDİ git kimliğinle commit atar. Push etmez; sonda komutları yazar.
cd "$(dirname "$0")/.." || exit 1
uye="$1"
case "$uye" in hasan|abdulkadir|semih) ;; *) echo "Kullanım: sh docs/katki_yukle.sh hasan|abdulkadir|semih"; exit 1;; esac
if [ -z "$(git config user.name)" ] || [ -z "$(git config user.email)" ]; then
	echo "Önce kimliğini ayarla:"
	echo '  git config user.name "Ad Soyad"'
	echo '  git config user.email "github-e-postan"'
	exit 1
fi
git checkout main -q || exit 1
dallar=""
tr -d '\r' < docs/katki_dosyalari.txt | grep "^$uye|" | while IFS='|' read -r u dal mesaj dosyalar; do
	git checkout -q -b "$dal" main || exit 1
	git add $dosyalar
	if git diff --cached --quiet; then echo "Atlandı (değişiklik yok): $dal"; else git commit -q -m "$mesaj" && echo "Commit: $dal"; fi
	git checkout -q main
done
echo
echo "Şimdi dalları gönder ve her biri için GitHub'da Pull Request aç:"
echo "  git push -u origin --all"
