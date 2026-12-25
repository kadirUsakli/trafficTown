#!/bin/sh
# Kullanım (depo kökünde): sh docs/ana_dal_hazirla.sh /yol/yeni-bos-klon
# Ortak dosyaları (üyelere ait olmayanları) hedef klasöre kopyalar. Üyelerin dosyaları dallarla gelir.
cd "$(dirname "$0")/.." || exit 1
hedef="$1"
[ -d "$hedef" ] || { echo "Hedef klasör yok: $hedef"; exit 1; }
liste=$(mktemp)
grep -v '^#' docs/katki_dosyalari.txt | cut -d'|' -f4 | tr ' ' '\n' | grep -v '^$' > "$liste"
printf '%s\n' _build _paketler tests/_build .git assets/databases/history.db >> "$liste"
tar --exclude-from="$liste" -cf - . | tar -C "$hedef" -xf -
rm -f "$liste"
echo "Ortak dosyalar kopyalandı: $hedef"
