# جينس SSD Lab — النسخة الأصلية (C Core + Windows .exe + Ubuntu .deb)

تم صنع هذه من محمود حازم

برنامج سطح مكتب احترافي بواجهة رسومية مبني بالكامل بلغة **C** (أقرب لغة للنواة وعتاد الهاردات) لإدارة وإصلاح هاردات **SSD** وإرجاعها زيرو للبيع.

## المميزات الأساسية
- **محرك خلفي بلغة C** يتعامل مباشرة مع `Win32 DeviceIoControl` على Windows و `/sys/block` + `O_DIRECT` على Linux Ubuntu.
- **اكتشاف تلقائي عند التوصيل (Hot-Plug)**: أول ما توصل هارد SSD باللابتوب يكتشفه البرنامج تلقائياً كل ثانيتين ويعرض حالته (مع قفل حماية يمنع لمس هارد نظام التشغيل).
- **تحليل عميق وتلقائي** (كشف ROM Mode، Read-Only، `SATAFIRM S11`، `SM2258XT/SM2259XT`، `Realtek/Maxio/Yeestor`، حجم القطاع، وجسر USB).
- **محرك إصلاح تكيّفي يضم 54 سكربتاً حقيقياً** داخل مجلد `scripts/` يتم تشغيلها بالتدرج حسب نتيجة كل فحص ولا يتوقف إلا عند نجاح الإصلاح أو إثبات التلف الفيزيائي.
- **إعادة كتابة الهارد من أول وجديد (Full Drive Rewrite)** بنمط `0x00` أو `0xFF -> 0x00` مع شريط تقدم مباشر ومعدل خطأ واختبار تحقق بعد الكتابة.
- **شاشة افتتاحية باسم المحل وشعار مخصص مع أنيميشن كتابة الكيبورد**: `تم صنع هذه من محمود حازم`.

## كيف تحصل على ملف Windows (`.exe`) وملف Ubuntu (`.deb`) تلقائياً من GitHub؟

1. أنشئ مستودعاً جديداً (Repository) على حسابك في GitHub (مثلاً: `genius-ssd-lab`).
2. ارفع جميع ملفات هذا المجلد إلى المستودع (بما فيها المجلد المخفي `.github/workflows/build.yml`).
3. ادخل إلى تبويب **Actions** في GitHub — ستجد عملية بناء تعمل تلقائياً على سيرفرين:
   - **Windows (`windows-latest`)** ← ينتج `GeniusSSDLab-Windows-x64.exe`
   - **Ubuntu (`ubuntu-latest`)** ← ينتج `genius-ssd-lab_1.0.0_amd64.deb`
4. بعد انتهاء البناء (حوالي دقيقتين)، اضغط على المهمة ونزّل الملفين من قسم **Artifacts**!

## البناء المحلي بدون GitHub (اختياري)

### على Ubuntu / Debian
```bash
sudo apt update && sudo apt install -y build-essential gcc libgtk-3-dev pkg-config dpkg-dev smartmontools hdparm nvme-cli gdisk parted fio ntfs-3g
chmod +x build_deb.sh
./build_deb.sh
sudo dpkg -i genius-ssd-lab_1.0.0_amd64.deb
sudo genius-ssd-lab
```

### على Windows (مع MinGW-w64)
```bat
build_windows.bat
```
