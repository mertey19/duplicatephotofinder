# 🔍 Duplicate Photo Finder

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)
![OpenCV](https://img.shields.io/badge/OpenCV-4.x-5C3EE8?logo=opencv&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.19%2B-064F8C?logo=cmake&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?logo=windows&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-yellow.svg)

A modern desktop app that scans a folder, finds **exact** and **visually similar**
photos, groups them with previews, highlights the best copy to keep, and lets you
**safely move** the duplicates to a backup folder — nothing is ever deleted by default.

> Built with C++17, Qt 6 Widgets and OpenCV. Clean dark UI designed to look great
> on screen and in a screen recording.

---

## ✨ Features

- **Folder selection** with an optional *include subfolders* switch.
- **Two detection modes:**
  - **Exact duplicates** — identical file bytes via **SHA-256**.
  - **Visually similar** — DCT-based **perceptual hash (pHash)** + Hamming distance,
    so it catches resized, re-compressed or slightly edited copies.
- **Adjustable similarity threshold** with a live *Strict → Balanced → Loose* slider.
- **Responsive scanning** on a background thread — the UI never freezes, with a
  live progress bar and the current file name.
- **Rich result cards:** thumbnails, file name, resolution, file size and full path.
- **Smart "keep" suggestion:** highest resolution → largest file → newest date.
- **Before/after summary:** photos scanned, duplicate groups, and potential space saved.
- **Safe cleanup:** moves selected duplicates to a `Duplicates_Backup` folder
  (auto-created, collision-safe), with a confirmation dialog and clear status messages.
- **Instant re-grouping:** change the mode or threshold after a scan and results
  update immediately, without re-reading any files.
- **Graceful error handling:** unreadable/corrupt files are skipped and counted.
- Supported formats: **JPG, JPEG, PNG, BMP, WEBP** (WEBP depends on your OpenCV/Qt build).

---

## 🧱 Tech Stack

| Area              | Technology                              |
| ----------------- | --------------------------------------- |
| Language          | C++17                                   |
| GUI               | Qt 6 Widgets                            |
| Image processing  | OpenCV 4.x (`imgcodecs`, `imgproc`, `core`) |
| Hashing           | SHA-256 via Qt `QCryptographicHash`; DCT pHash via OpenCV |
| Build system      | CMake (≥ 3.19)                          |
| Threading         | `QThread` worker + queued signals       |

No OpenSSL or extra crypto dependency is required — SHA-256 ships with Qt.

---

## 📸 Screenshots

> Add your screenshots to `assets/screenshots/` and they will render here.

| Main window | Scanning | Results |
| ----------- | -------- | ------- |
| ![Main](assets/screenshots/main_window.png) | ![Scanning](assets/screenshots/scanning.png) | ![Results](assets/screenshots/results.png) |

---

## 📁 Project Structure

```
DuplicatePhotoFinder/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── src/
│   ├── main.cpp              # entry point + dark theme (QSS)
│   ├── MainWindow.{h,cpp}    # all GUI logic
│   ├── ImageScanner.{h,cpp}  # background worker: enumerate + hash images
│   ├── DuplicateDetector.{h,cpp} # shared data model + grouping algorithm
│   ├── ImageHash.{h,cpp}     # aHash / dHash / pHash + Hamming distance
│   └── FileUtils.{h,cpp}     # SHA-256, sizes, safe move-to-backup
└── assets/
    └── screenshots/
```

The **GUI layer** (`MainWindow`) is fully separated from the **detection layer**
(`ImageScanner`, `DuplicateDetector`, `ImageHash`, `FileUtils`), which has no Qt-widget
dependency and could be reused or unit-tested on its own.

---

## 🛠️ Installation (Windows)

You need three things: a **C++ compiler (MSVC 2022)**, **Qt 6** and **OpenCV 4**.

### 1. Visual Studio 2022 (MSVC)
Install **Visual Studio 2022** (Community is free) or the **Build Tools for Visual
Studio 2022**, with the *"Desktop development with C++"* workload. This provides the
MSVC compiler that matches the Qt build below.

### 2. Qt 6
Install via the [Qt Online Installer](https://www.qt.io/download-qt-installer) and
select **Qt 6.x → MSVC 2022 64-bit**. A typical path is:

```
C:\Qt\6.8.3\msvc2022_64
```

### 3. OpenCV 4
Download the prebuilt Windows release from
[opencv.org/releases](https://opencv.org/releases/) and run the self-extractor
(e.g. to `C:\opencv`). The CMake config lives in:

```
C:\opencv\build         (contains OpenCVConfig.cmake)
C:\opencv\build\x64\vc16\bin   (contains opencv_world4xx.dll — needed at runtime)
```

> The prebuilt `vc16` binaries are compatible with the MSVC 2022 toolchain.

---

## 🚀 Build & Run

### Option A — Qt Creator (easiest)
1. Open **Qt Creator** → *File ▸ Open File or Project…* → select `CMakeLists.txt`.
2. Choose the **Qt 6.x MSVC 2022 64-bit** kit when prompted.
3. In *Projects ▸ Build ▸ CMake*, add a variable so OpenCV is found:
   - `OpenCV_DIR` = `C:/opencv/build`
4. Press **Run** (▶). Qt Creator deploys the Qt DLLs automatically.
   Make sure `C:\opencv\build\x64\vc16\bin` is on your `PATH` so the OpenCV DLL loads.

### Option B — Command line (CMake + MSVC)
From the project root:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64" ^
  -DOpenCV_DIR="C:/opencv/build"

cmake --build build --config Release
```

Run the app:

```powershell
.\build\Release\DuplicatePhotoFinder.exe
```

`windeployqt` runs automatically after the build and copies the required Qt runtime
next to the executable. For OpenCV, either add `C:\opencv\build\x64\vc16\bin` to your
`PATH`, or copy `opencv_world4xx.dll` into the same folder as the `.exe`.

> Adjust the Qt and OpenCV paths to match your installation.

---

## ⚙️ How It Works

1. **Enumerate** — `QDirIterator` walks the folder (optionally recursively),
   keeping only supported image extensions and skipping the `Duplicates_Backup` folder.
2. **Fingerprint (background thread)** — each file is read **once** into memory:
   - **SHA-256** is computed from the raw bytes (exact-duplicate key).
   - The same bytes are decoded with `cv::imdecode` to get the **resolution** and a
     **64-bit perceptual hash** (32×32 grayscale → DCT → low-frequency bits vs. median).
   - Reading the bytes ourselves (instead of `cv::imread(path)`) also avoids OpenCV's
     failure on non-ASCII/Unicode paths on Windows.
3. **Group**
   - *Exact mode*: bucket images by SHA-256.
   - *Visual mode*: compare perceptual hashes pairwise by **Hamming distance** and
     cluster everything within the threshold using **union-find**.
4. **Pick the keeper** — within each group the best photo is chosen by
   *higher resolution → larger file size → newest modified date*.
5. **Summarize & display** — groups are sorted by reclaimable space and rendered as
   cards; the summary shows photos scanned, groups found and potential space saved.
6. **Safe move** — selected duplicates are *moved* (never deleted) into
   `Duplicates_Backup`, with collision-safe renaming and a confirmation dialog.

Because every photo's hashes are cached after a scan, changing the **mode** or
**threshold** only re-runs the (very cheap) grouping step — no files are re-read.

---

## 🧭 Future Improvements

- BK-tree / LSH indexing to scale visual matching beyond O(n²) for huge libraries.
- Parallel decoding/hashing with `QtConcurrent` across CPU cores.
- Optional **SQLite cache** so re-scanning a folder is near-instant.
- One-click **restore** from the backup folder.
- Side-by-side **compare view** with zoom.
- More formats (HEIC, TIFF, camera RAW) and EXIF-aware "keep" rules.
- Drag-and-drop folders and a light/dark theme toggle.

---

## 📄 License

Released under the **MIT License** — see [LICENSE](LICENSE).
