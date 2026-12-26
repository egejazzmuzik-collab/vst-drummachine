# RESONIX DRUM — Browser Build Starter

Bu paket, bilgisayara geliştirme aracı kurmadan GitHub web arayüzü ve GitHub Actions ile Windows/macOS derlemesi başlatmak için hazırlanmıştır.

## Bilgisayara kurulum yok

Gereken tek şey bir GitHub hesabı ve web tarayıcısıdır. GitHub Actions derleme işlemini GitHub'ın bulut makinelerinde yapar.

## Kurulum

1. https://github.com adresinde oturum açın veya ücretsiz hesap oluşturun.
2. Sağ üstteki `+` menüsünden `New repository` seçin.
3. Repository name alanına `resonix-drum` yazın.
4. Ticari ürün kaynak kodunu gizli tutmak için `Private` seçin.
5. `Create repository` düğmesine basın.
6. Bu ZIP'i bilgisayarınızda açın. İçindeki dosyaları GitHub deposuna web arayüzünden yükleyin:
   - Depoda `Add file` > `Upload files`
   - ZIP'in içindeki dosya ve klasörleri sürükleyip bırakın. `.github` klasörünün de yüklendiğinden emin olun.
   - `Commit changes` ile kaydedin.
7. Depoda `Actions` sekmesine gidin. `Build RESONIX DRUM` iş akışını seçip `Run workflow` düğmesine basın.
8. Windows ve macOS işleri tamamlandığında ilgili işin `Artifacts` bölümünden paketleri indirin.

## Neler derlenir?

- Windows: VST3
- macOS: VST3 + AU
- macOS hedefi: Apple Silicon ve Intel için universal derleme hedefi

## Ücret

GitHub Free planında özel depolar için aylık dahil Actions kotası vardır. Kullanım; işletim sistemi, çalışma süresi ve depolama miktarına göre değişir. Genel depolarda standart runner kullanımı ücretsizdir ancak kaynak kodu herkese açık olur. Güncel sınırlar:
https://docs.github.com/en/actions/concepts/billing-and-usage

## Önemli

- GitHub Actions derlemesi için kaynak kodunun GitHub deposuna yüklenmesi gerekir.
- Özel depo önerilir; kaynak kodu herkese açık olmaz.
- İlk macOS derlemesinin imzalı/notarize edilmiş dağıtım paketi olması beklenmemelidir. Bu ilk aşamada test amaçlı plugin çıktısıdır.
- Bu prototipte henüz sample import, step sequencer, preset sistemi ve mixer yoktur. İlk hedef derleme zincirini doğrulamaktır.
- JUCE Starter lisansı, JUCE'nin güncel lisans koşullarına göre yıllık 20.000 USD gelir/fonlama sınırına sahiptir. Ticari kullanım öncesinde lisans koşullarını kontrol edin:
https://juce.com/get-juce/
