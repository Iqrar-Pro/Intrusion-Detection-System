# CYBERGUARD - Intrusion Detection System

CyberGuard is an offline-first desktop intrusion detection application built with C++17 and Qt 6 Widgets. It analyzes imported CSV network-traffic datasets and uses a Hoeffding Tree with incremental learning to identify records that may be suspicious.

**Developed by Iqrar Ilyas**

## Features
- CSV dataset analysis, validation, preview and background loading
- Dataset processing controls with progress, recent detections and event log
- Stratified train/test evaluation with accuracy, precision, recall and F1-score
- Smoothed probability calibration for model risk estimates
- Bounded class-aware reservoir sampling for numeric feature management
- Risk-prioritized alerts with persistent reviewed status
- Model analytics, scan history, notifications and PDF reports
- Full-screen animated splash screen and redesigned CyberGuard logo

## Architecture
- `DatasetLoader` / `Dataset`: CSV analysis, validation, feature encoding and background loading
- `DetectionEngine`: train/test partitioning, model predictions, calibration, alerts and metrics
- `HoeffdingTree`: incremental decision tree using information gain and the Hoeffding bound
- `AlertManager` (`Alert.h`): `std::priority_queue` plus complete alert review history
- `Report`: scan snapshots, persistent JSON history, HTML and PDF exports
- `MainWindow` and page classes: Qt Widgets interface and dashboard navigation

## Processing and evaluation
Labeled records are separated using a deterministic, stratified 70/30 split. The model is trained only on the training partition. A smoothed histogram calibrator is fitted from prequential predictions made within that training partition. During the held-out test phase, both the model and calibrator are frozen; test labels are used only to calculate evaluation metrics.

The positive class is `suspicious`. Labels `normal`, `benign` and `0` are treated as normal; other non-empty labels are treated as suspicious. Unlabeled records can receive detections but do not contribute to training or evaluation metrics.

Accuracy = (TP + TN) / all

Precision = TP / (TP + FP)

Recall = TP / (TP + FN)

F1 = 2TP / (2TP + FP + FN)

## Numeric feature sampling
Each numeric feature observer maintains a bounded reservoir for each class. Each class reservoir holds up to 1,024 values, helping preserve rare-class examples while keeping sample memory bounded. A compact random generator is used per reservoir to avoid the memory overhead of heavyweight random engines.

## Large CSV handling
CSV files are loaded on a background thread so the interface remains responsive. The loader estimates initial memory capacity from file size, caps upfront allocation, grows storage as needed, and reports progress while reading. The application applies the configured maximum-record limit.

## Alert history
Alerts are prioritized by risk. Reviewing an alert updates its status in the saved scan history. Reviewed and pending states are included in scan details and exported reports, and remain available after restarting the application.

## Build and run
Requirements: Qt 6 Widgets, CMake 3.16+ and MinGW or GCC.

Windows: open the project folder in VS Code and press F5, or run `build_and_run.ps1`. Adjust `CMAKE_PREFIX_PATH` in `CMakeLists.txt` if Qt is installed elsewhere.

```bash
cmake -S . -B build -G "MinGW Makefiles" -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Scope and limitations
CyberGuard analyzes imported CSV datasets; direct network packet capture is not included. Risk scores are calibrated model estimates, not proof of an attack or a guarantee of security. Results should be reviewed by a human analyst. Reports and history retain up to 200 highest-risk suspicious records per scan.
