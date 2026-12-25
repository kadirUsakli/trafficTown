# GitHub'a yükleme kılavuzu (33. Ekip)

Amaç: her üye kendi görevlerinin kodunu **kendi GitHub hesabıyla** depoya yüklesin.
Kim hangi dosyaları yüklüyor: `docs/KATKI_VE_GOREV_DAGILIMI.md`.
Sıra önemli: **önce Hasan 1. bölümü bitirir**, sonra Abdulkadir ve Semih 2. bölümü yapar.

---

## 0. Herkesin ön hazırlığı (bir kere)

Komutları nerede çalıştıracağın işletim sistemine göre değişir:

| | Windows | macOS | Linux (Hasan) |
|---|---|---|---|
| Komut penceresi | **Git Bash** (Git kurunca gelir; Başlat menüsünde ara) | **Terminal** (Spotlight'ta "Terminal") | Terminal |
| Git kurulumu | <https://git-scm.com/download/win> (hepsini varsayılan bırak) | Terminalde `git --version` yaz; yüklü değilse "Yükle" çıkar, kabul et (ya da `brew install git`) | Genelde yüklü |
| GitHub CLI (giriş için) | `winget install GitHub.cli` (ya da <https://cli.github.com>) | `brew install gh` (ya da <https://cli.github.com>) | `sudo pacman -S github-cli` |

1. **GitHub hesabın olsun** (<https://github.com>); e-postanı doğrula.
2. **GitHub'a giriş yap:** terminalde `gh auth login` → "GitHub.com" → "HTTPS" → "Login with a web browser". (GitHub Desktop da kullanabilirsin; o zaman komutlar yerine arayüzü kullanırsın, ama `sh docs/katki_yukle.sh ...` adımını yine terminalden çalıştırman gerekir.)
3. **Git kimliğini ayarla** (commit'lerde adın görünür; e-posta GitHub hesabındakiyle aynı olsun):
   ```sh
   git config --global user.name "Ad Soyad"
   git config --global user.email "github-e-postan@ornek.com"
   ```
4. **Sadece Windows:** uzun dosya yollarına izin ver (3B model klasörlerinde gerekir):
   ```sh
   git config --global core.longpaths true
   ```

> Aşağıdaki bütün komutlar Windows'ta **Git Bash**'te, macOS'ta **Terminal**'de çalışır. Windows'ta PowerShell veya "Komut İstemi" kullanma (`sh` bulunamaz). Windows'ta yol yazarken `\` yerine `/` kullan (örn. `cd ~/Documents/trafik-kasabasi`).

---

## 1. Hasan: depoyu kur (ilk adım)

1. GitHub'da **New repository** → adı örn. `trafik-kasabasi` → **Private** (veya hoca isterse Public) → "Add a README" **işaretleme** → Create.
2. Depoya üyeleri ekle: **Settings → Collaborators → Add people** → Abdulkadir ve Semih'in GitHub kullanıcı adları. Onlar e-postadaki daveti kabul edecek.
3. Boş depoyu klonla ve ortak dosyaları içine kopyala:
   ```sh
   git clone https://github.com/<senin-kullanici-adin>/trafik-kasabasi.git
   cd /yol/glist/myglistapps/IsometricScene
   sh docs/ana_dal_hazirla.sh /yol/trafik-kasabasi
   ```
4. `main` dalını gönder:
   ```sh
   cd /yol/trafik-kasabasi
   git add -A
   git commit -m "Proje iskeleti: ortak dosyalar, varlıklar, haftalık raporlar, belgeler"
   git push -u origin main
   ```
5. Üyelerin paketlerini hazırla ve gönder (WhatsApp/Drive/e-posta):
   ```sh
   cd /yol/glist/myglistapps/IsometricScene
   sh docs/uye_paketi.sh abdulkadir
   sh docs/uye_paketi.sh semih
   sh docs/uye_paketi.sh hasan
   ```
   Çıkan `_paketler/abdulkadir.zip` ve `_paketler/semih.zip` dosyalarını arkadaşlarına, depo adresini de yaz.
6. Kendi işini yükle (3. bölümü kendin için uygula; paket `hasan.zip`).

---

## 2. Abdulkadir ve Semih: kendi işinizi yükleyin

`<uye>` yerine `abdulkadir` veya `semih` yaz.

1. **Daveti kabul et** (GitHub e-postası veya bildirimleri).
2. **Depoyu klonla:**
   ```sh
   git clone https://github.com/<hasanin-kullanici-adi>/trafik-kasabasi.git
   cd trafik-kasabasi
   ```
3. **Kimliğini bu depo için kontrol et:**
   ```sh
   git config user.name
   git config user.email
   ```
   İkisi de senin bilgilerin olmalı. Değilse 0. bölümün 3. adımını tekrarla.
4. **Zip'i depo üzerine aç.** Dosyalar `trafik-kasabasi` klasörünün **içine** (`src`, `docs` klasörleri depodakilerle birleşecek şekilde) açılmalı; yeni bir alt klasör oluşmamalı. Kontrol: açtıktan sonra depo klasöründe `docs/katki_yukle.sh` ve `src/` (senin dosyaların) olmalı.
   - **macOS** (Terminal, depo klasöründeyken; Finder'a çift tıklama yapma, o ayrı klasör açar):
     ```sh
     unzip -o ~/Downloads/<uye>.zip
     ```
   - **Windows** (Git Bash'te `unzip` yoktur; şu ikisinden biri):
     - Başlat menüsünden **PowerShell** aç, depo klasörüne gir ve çalıştır:
       ```powershell
       cd $HOME\Documents\trafik-kasabasi
       Expand-Archive -Force -Path $HOME\Downloads\<uye>.zip -DestinationPath .
       ```
     - ya da zip'e sağ tık → **Tümünü ayıkla** → hedef yolu `trafik-kasabasi` klasörünün yolu yap (varsayılan olarak zip'in adıyla yeni klasör önerir, onu **sil**).
   - (Zip'in yolu farklıysa onu yaz; yol Git Bash'te `~/Downloads/...`, PowerShell'de `$HOME\Downloads\...` olur.)
5. **Commit'leri oluştur** (Windows'ta bu adımdan itibaren yine **Git Bash**'e dön; PowerShell'de `sh` yoktur) (her görev grubu için ayrı dal açar, senin kimliğinle commit atar):
   ```sh
   sh docs/katki_yukle.sh <uye>
   ```
   Çıktıda `Commit: <uye>/...` satırlarını görmelisin.
6. **Dalları GitHub'a gönder:**
   ```sh
   git push -u origin --all
   ```
7. **Pull Request aç:** GitHub'da depo sayfasını aç; üstte çıkan sarı "Compare & pull request" düğmesine bas (her dal için) → **Create pull request**. Hasan (veya sen) **Merge pull request** der. Tüm dallar birleşince proje tam olur.
8. Birleştirdikten sonra bilgisayarına çek:
   ```sh
   git checkout main
   git pull
   ```

> Not: `katki_yukle.sh` dallara geçtiği için, dallar `main`'e birleşene kadar kendi dosyaların çalışma klasöründe görünmeyebilir. Normaldir; birleştirip `git pull` yapınca geri gelir.

---

## 3. Hasan: kendi dosyaların ve birleştirme

1. `hasan.zip`'i klonladığın deponun (`trafik-kasabasi`) üzerine aç, sonra:
   ```sh
   sh docs/katki_yukle.sh hasan
   git push -u origin --all
   ```
2. GitHub'da **herkesin** Pull Request'lerini sırayla **Merge** et (üyeler kendi PR'larını da birleştirebilir). Hepsi bitince:
   ```sh
   git checkout main
   git pull
   ```

---

## 4. Son kontrol (herkes)

Hepsi birleşince, kendi bilgisayarında:

```sh
git clone https://github.com/<hasanin-kullanici-adi>/trafik-kasabasi.git
cd trafik-kasabasi
sh tests/build_tests.sh        # "80 passed, 0 failed" yazmalı
```

`tests/build_tests.sh` için gerekenler: macOS'ta Xcode komut satırı araçları (`xcode-select --install`) ve `brew install glm`; Windows'ta GlistEngine kurulumundaki derleyici (betik onu kendisi bulur); ayrıntı için `README.md`. Bu adım bilgisayarında derleyici yoksa atlanabilir; asıl iş GitHub'da katkının görünmesidir.

GitHub'da depo sayfasında **Insights → Contributors** bölümünde üç kişinin de katkısı görünmelidir.

---

## Sık sorunlar

| Sorun | Çözüm |
|---|---|
| `Önce kimliğini ayarla` uyarısı | 0. bölüm, 3. adım. |
| `Permission denied` / `403` | Daveti kabul etmedin veya yanlış hesapla giriş yaptın: `gh auth status`, gerekirse `gh auth login`. |
| `fatal: not a git repository` | Depo klasörüne girmedin: `cd trafik-kasabasi`. |
| `unzip: command not found` (Windows) | Normal. 2. bölüm 4. adımdaki PowerShell komutunu veya "Tümünü ayıkla"yı kullan. |
| `sh: command not found` / `\r: command not found` (Windows) | PowerShell'desin; **Git Bash** aç. Depoyu klonladıysan betikler `.gitattributes` sayesinde LF kalır; hâlâ olursa zip'i yeniden aç. |
| `Filename too long` (Windows) | `git config --global core.longpaths true` |
| `xcode-select` penceresi çıktı (macOS) | "Yükle"yi kabul et, bitince komutu tekrarla. |
| Zip'i açınca `__MACOSX` klasörü veya `.DS_Store` görünüyor (macOS) | Zararsız; `.gitignore` bunları dışarıda bırakır, `__MACOSX`'i silebilirsin. |
| Commit'te adım yanlış görünüyor | `git config user.name` / `user.email` doğru mu bak; commit'ten önce düzeltmen gerekir. Emin değilsen Hasan'a sor, kendin geçmişi değiştirme. |
| `katki_yukle.sh`: "Atlandı (değişiklik yok)" | Zip'i depo klasörünün üstüne açmamışsın. 4. adımı tekrarla. |
