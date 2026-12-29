
#include "AboutPage.h"
#include "Theme.h"
#include "IconFactory.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QFont>

static QFrame* createInfoCard(
    const QString& title,
    const QString& description)
{
    auto* card = Theme::makeCard();

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);

    auto* heading = Theme::makeSectionTitle(title);
    layout->addWidget(heading);

    auto* body = new QLabel(description);
    body->setTextFormat(Qt::RichText);
    body->setWordWrap(true);
    body->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);

    layout->addWidget(body, 1);

    return card;
}

AboutPage::AboutPage(QWidget* parent)
    : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);

    root->setContentsMargins(24, 22, 24, 24);
    root->setSpacing(16);

    // =========================================
    // PROJECT HEADER
    // =========================================

    auto* header = Theme::makeCard();

    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(24, 22, 24, 22);
    headerLayout->setSpacing(20);

    auto* shield = new QLabel;

    shield->setPixmap(
        IconFactory::make(
            IconFactory::Icon::Shield,
            Theme::Accent,
            56
        ).pixmap(56, 56)
    );

    shield->setFixedSize(64, 64);
    shield->setAlignment(Qt::AlignCenter);

    headerLayout->addWidget(shield);

    auto* headerText = new QVBoxLayout;
    headerText->setSpacing(7);

    auto* projectTitle = new QLabel(
        "INTRUSION DETECTION SYSTEM"
    );

    QFont titleFont;
    titleFont.setPointSize(17);
    titleFont.setBold(true);

    projectTitle->setFont(titleFont);
    projectTitle->setStyleSheet(
        "color: #E5F3FF;"
    );

    auto* subtitle = new QLabel(
        "With Streaming Hoeffding Trees"
    );

    subtitle->setStyleSheet(
        "color: #22C5D9; font-size: 11pt; font-weight: 600;"
    );

    auto* university = new QLabel(
        "Department of Computer Science & IT"
        "  |  University of Mianwali"
    );

    university->setStyleSheet(
        "color: #91A4BD; font-size: 9pt;"
    );

    university->setWordWrap(true);

    headerText->addWidget(projectTitle);
    headerText->addWidget(subtitle);
    headerText->addWidget(university);

    headerLayout->addLayout(headerText, 1);

    root->addWidget(header);

    // =========================================
    // PURPOSE AND DEVELOPER INFORMATION
    // =========================================

    auto* topRow = new QHBoxLayout;
    topRow->setSpacing(16);

    topRow->addWidget(
        createInfoCard(
            "Project Purpose",
            "<b>Intrusion Detection with Streaming Hoeffding Trees</b>"
            " is a cybersecurity application developed to identify "
            "potentially suspicious network activities.<br><br>"
            "Its main purpose is to process network records from CSV "
            "datasets, classify activities as normal or suspicious, "
            "and organize important security alerts according to "
            "their risk levels.<br><br>"
            "The project demonstrates the practical use of "
            "C++, machine learning and data structures."
        ),
        1
    );

    topRow->addWidget(
        createInfoCard(
            "Developer Information",
            "<b>Developed by:</b><br>"
            "Muhammad Iqrar Ilyas Khan<br><br>"
            "<b>University:</b><br>"
            "University of Mianwali<br><br>"
            "<b>Department:</b><br>"
            "Computer Science & IT<br><br>"
            "<b>Project:</b><br>"
            "Data Structures & Algorithms<br><br>"
            "<b>Creation Date (proposal):</b><br>"
            "13 October 2026"
        ),
        1
    );

    root->addLayout(topRow);

    // =========================================
    // HOW THE PROJECT WORKS
    // =========================================

    root->addWidget(
        Theme::makeSectionTitle("How the System Works")
    );

    auto* workingCard = createInfoCard(
        "Detection Workflow",
        "<b>1. Dataset Loading</b><br>"
        "The user loads a CSV file containing network traffic records. "
        "The system reads and prepares the records for processing.<br><br>"

        "<b>2. Streaming Processing</b><br>"
        "Records are processed incrementally instead of requiring "
        "the entire dataset to be learned at once.<br><br>"

        "<b>3. Threat Classification</b><br>"
        "The Hoeffding Tree predicts whether each network record "
        "is normal or potentially suspicious.<br><br>"

        "<b>4. Alert Generation</b><br>"
        "Suspicious records generate security alerts. Their risk "
        "scores help determine their priority.<br><br>"

        "<b>5. Results and Evaluation</b><br>"
        "The dashboard displays detection statistics, alert history "
        "and available performance measures."
    );

    root->addWidget(workingCard);

    // =========================================
    // TECHNICAL DETAILS
    // =========================================

    root->addWidget(
        Theme::makeSectionTitle("Core Technologies")
    );

    auto* techRow = new QHBoxLayout;
    techRow->setSpacing(16);

    techRow->addWidget(
        createInfoCard(
            "Hoeffding Tree",
            "The Hoeffding Tree is an incremental decision-tree "
            "algorithm designed for streaming data.<br><br>"
            "It learns from incoming records and uses feature "
            "statistics and the Hoeffding bound to decide when "
            "to create a split.<br><br>"
            "This project implements its own C++ version."
        ),
        1
    );

    techRow->addWidget(
        createInfoCard(
            "Heap Priority Queue",
            "Suspicious records are stored as security alerts "
            "in a C++ priority queue.<br><br>"
            "The binary max-heap keeps the highest-risk alert "
            "at the top.<br><br>"
            "<b>Push:</b> O(log n)<br>"
            "<b>Top:</b> O(1)<br>"
            "<b>Pop:</b> O(log n)"
        ),
        1
    );

    techRow->addWidget(
        createInfoCard(
            "Performance Evaluation",
            "The system uses test-then-train evaluation.<br><br>"
            "Each record is predicted first and then compared "
            "with its actual label before model training.<br><br>"
            "Available performance measures include:<br>"
            "&bull; Accuracy<br>"
            "&bull; Precision<br>"
            "&bull; Recall<br>"
            "&bull; F1-score"
        ),
        1
    );

    root->addLayout(techRow);

    // =========================================
    // TECHNOLOGY STACK
    // =========================================

    root->addWidget(
        createInfoCard(
            "Technology Stack",
            "<b>Programming Language:</b> C++17<br>"
            "<b>Graphical Interface:</b> Qt Widgets<br>"
            "<b>Build System:</b> CMake<br>"
            "<b>Data Input:</b> CSV files<br>"
            "<b>Machine Learning:</b> Hoeffding Tree<br>"
            "<b>Data Structure:</b> Binary Max-Heap"
        )
    );

    // =========================================
    // DEVELOPER BRANDING FOOTER
    // =========================================

    auto* footer = new QVBoxLayout;
    footer->setSpacing(7);
    footer->setContentsMargins(0, 18, 0, 8);

    auto* logo = new QLabel;

    logo->setPixmap(
        IconFactory::make(
            IconFactory::Icon::Shield,
            Theme::Accent,
            46
        ).pixmap(46, 46)
    );

    logo->setAlignment(Qt::AlignCenter);

    auto* developerName = new QLabel(
        "MUHAMMAD IQRAR ILYAS KHAN"
    );

    QFont developerFont;
    developerFont.setPointSize(11);
    developerFont.setBold(true);

    developerName->setFont(developerFont);
    developerName->setAlignment(Qt::AlignCenter);

    developerName->setStyleSheet(
        "color: #22C5D9; letter-spacing: 1px;"
    );

    auto* footerText = new QLabel(
        "Developed at University of Mianwali"
    );

    footerText->setAlignment(Qt::AlignCenter);

    footerText->setStyleSheet(
        "color: #91A4BD; font-size: 9pt;"
    );

    footer->addWidget(logo);
    footer->addWidget(developerName);
    footer->addWidget(footerText);

    root->addLayout(footer);
}
