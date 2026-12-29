# Intrusion Detection System
### With Streaming Hoeffding Trees

A desktop-based cybersecurity application developed in C++ and Qt Widgets to identify potentially suspicious network activities using incremental machine learning and data structures.

## Project Overview

The Intrusion Detection System processes network traffic records from CSV datasets and classifies them as normal or potentially suspicious.

It uses a Streaming Hoeffding Tree for incremental learning and a heap-based priority queue to prioritize security alerts according to their risk levels.

The application provides a graphical dashboard for dataset management, real-time processing simulation, detection results, security alerts, and model performance analysis.

## Key Features

- **Dataset Management:** Load and preview network traffic datasets in CSV format.
- **Streaming Processing:** Process dataset records incrementally.
- **Hoeffding Tree:** Classify network records using an online decision-tree learning approach.
- **Threat Detection:** Identify potentially suspicious network activities.
- **Alert Prioritization:** Organize security alerts using a heap-based priority queue.
- **Dashboard:** View system status and important detection statistics.
- **Detection Results:** Examine classification results and detected records.
- **Model Analytics:** Review model performance and evaluation metrics.
- **Settings:** Configure available detection and model parameters.

## Technologies Used

| Technology | Purpose |
|---|---|
| C++17 | Core programming language |
| Qt 6 Widgets | Graphical user interface |
| CMake | Build configuration |
| Hoeffding Tree | Incremental machine learning |
| Binary Max-Heap | Security alert prioritization |
| CSV | Dataset input format |

## How It Works

1. **Dataset Loading:** The user selects a CSV dataset.
2. **Data Preparation:** The system reads and prepares network records.
3. **Streaming Processing:** Records are processed incrementally.
4. **Classification:** The Hoeffding Tree classifies records.
5. **Alert Generation:** Potentially suspicious records generate security alerts.
6. **Priority Management:** Alerts are organized according to their risk levels using a heap.
7. **Performance Evaluation:** The system calculates available evaluation metrics, including accuracy, precision, recall, and F1-score.

## Project Structure

```text
Intrusion-Detection-System/
│
├── include/          # Header files
├── src/              # C++ source files
├── .vscode/          # VS Code build and debug configuration
│
├── CMakeLists.txt    # CMake project configuration
├── README.md         # Project documentation
├── .gitignore        # Git ignore rules
└── build_and_run.ps1 # Build and run script
```

## Requirements

- Windows 10 or Windows 11
- C++17 compatible compiler
- Qt 6 with Widgets component
- CMake
- MinGW or another compatible C++ toolchain

## Build and Run

1. Clone the repository:

```bash
git clone https://github.com/Iqrar-Pro/Intrusion-Detection-System.git
```

2. Open the project directory in VS Code or a compatible C++ IDE.
3. Configure Qt 6 and the C++ compiler.
4. Configure and build the project using CMake.
5. Run the generated application.

## Performance Evaluation

The system provides classification performance measurements such as:

- Accuracy
- Precision
- Recall
- F1-Score

Actual results depend on the selected dataset and evaluation process.

## Project Information

**Project Title:** Intrusion Detection with Streaming Hoeffding Trees

**Developer:** Muhammad Iqrar Ilyas Khan

**Department:** Computer Science & IT

**University:** University of Mianwali

**Project Type:** BS Computer Science – Data Structures Project

## Future Improvements

- Live network traffic monitoring.
- Support for additional datasets.
- Further improvements in detection accuracy.
- Advanced security analytics and reporting.

## Repository

GitHub: https://github.com/Iqrar-Pro/Intrusion-Detection-System

---

**Developed by Muhammad Iqrar Ilyas Khan**  
University of Mianwali | Department of Computer Science & IT