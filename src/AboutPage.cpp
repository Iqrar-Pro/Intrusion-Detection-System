
#include "AboutPage.h"
#include "Logo.h"
#include "Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QSizePolicy>

namespace {

QFrame* infoCard(const QString& heading, const QString& body)
{
    auto* card = Theme::makeCard();

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(9);

    auto* title = Theme::makeSectionTitle(heading);

    auto* text = Theme::makeMutedLabel(body);
    text->setWordWrap(true);
    text->setStyleSheet(
        "font-size:10pt;"
        "color:#B8C8DC;"
    );

    layout->addWidget(title);
    layout->addWidget(text);

    return card;
}

}

AboutPage::AboutPage(QWidget* parent)
    : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(18);

    // Hero card
    auto* hero = Theme::makeCard();

    auto* heroLayout = new QVBoxLayout(hero);
    heroLayout->setContentsMargins(28, 26, 28, 26);
    heroLayout->setSpacing(10);

    // Logo
    auto* logo = new QLabel;
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(Logo::pixmap(112));

    heroLayout->addWidget(logo);

    // Main heading
    auto* name = new QLabel("CYBERGUARD");
    name->setAlignment(Qt::AlignCenter);
    name->setStyleSheet(
        "font-size:25pt;"
        "font-weight:800;"
        "letter-spacing:5px;"
        "color:#F3FAFF;"
    );

    heroLayout->addWidget(name);

    // Blue subtitle
    auto* subtitle = new QLabel(
        "INTELLIGENT INTRUSION DETECTION SYSTEM"
    );

    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet(
        "font-size:9pt;"
        "font-weight:700;"
        "letter-spacing:2px;"
        "color:#38D9F5;"
    );

    heroLayout->addWidget(subtitle);

    // Removed small introductory description

    root->addWidget(hero);

    // About the System
    root->addWidget(
        Theme::makeSectionTitle("About the System")
    );

    root->addWidget(infoCard(
        "Purpose and Workflow",
        "The system imports CSV datasets and checks their structure and data quality. "
        "Selected features are analyzed by a machine-learning model to distinguish normal "
        "records from records that appear suspicious. Results are presented with risk scores "
        "so that users can investigate records that need attention."
    ));

    // Detection and Risk cards
    auto* row = new QHBoxLayout;
    row->setSpacing(16);

    row->addWidget(infoCard(
        "Detection Engine",
        "CyberGuard uses a Hoeffding Tree machine-learning model. The model learns patterns from the "
        "training portion of labeled data and applies the learned model to a separate test "
        "portion. Numeric feature values are managed with bounded, class-aware reservoir sampling."
    ), 1);

    row->addWidget(infoCard(
        "Risk and Alerts",
        "Estimated suspicious probabilities are calibrated using training observations. "
        "Potential threats are assigned priority levels and organized so higher-risk alerts "
        "can be reviewed first. Reviewed alert status is stored with scan history."
    ), 1);

    root->addLayout(row);

    // Analysis and Reports
    root->addWidget(infoCard(
        "Analysis and Reports",
        "CyberGuard provides model evaluation measures such as accuracy, precision, recall "
        "and F1-score when labeled test records are available. Users can inspect detection "
        "results, view scan records, and export a report for further review."
    ));

    // Disclaimer
    auto* note = Theme::makeMutedLabel(
        "CyberGuard analyzes imported CSV data. It does not directly capture network packets. "
        "Its results are decision-support estimates and should be reviewed by a human analyst."
    );

    note->setAlignment(Qt::AlignCenter);
    note->setWordWrap(true);
    note->setStyleSheet(
        "color:#8FA3BF;"
        "font-size:9pt;"
        "padding:8px;"
    );

    root->addWidget(note);

    // Divider
    auto* divider = new QFrame;
    divider->setFrameShape(QFrame::HLine);
    divider->setStyleSheet(
        "color:#2B4467;"
        "background:#2B4467;"
        "max-height:1px;"
    );

    root->addWidget(divider);

    // Developer
    auto* developer = new QLabel(
        "Developed by Iqrar Ilyas"
    );

    developer->setAlignment(Qt::AlignCenter);
    developer->setStyleSheet(
        "font-size:10pt;"
        "font-weight:700;"
        "letter-spacing:1px;"
        "color:#38D9F5;"
        "padding:8px;"
    );

    root->addWidget(developer);
}
