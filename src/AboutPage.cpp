#include "AboutPage.h"
#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

static QFrame* infoCard(const QString& title, const QString& html)
{
    auto* card = Theme::makeCard();
    auto* l = new QVBoxLayout(card);
    l->setContentsMargins(18, 16, 18, 16);
    l->setSpacing(8);
    l->addWidget(Theme::makeSectionTitle(title));
    auto* body = new QLabel(html);
    body->setTextFormat(Qt::RichText);
    body->setWordWrap(true);
    body->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    l->addWidget(body);
    l->addStretch();
    return card;
}

AboutPage::AboutPage(QWidget* parent) : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    root->addWidget(infoCard("Project",
        "<b style='font-size:13pt'>Intrusion Detection with Streaming Hoeffding Trees</b><br>"
        "Data Structures &amp; Algorithms project - Department of Computer Science &amp; IT, University of Mianwali.<br><br>"
        "<span style='color:#8FA3BF'>Student:</span> Iqrar Ilyas &nbsp;&nbsp; "
        "<span style='color:#8FA3BF'>Roll No:</span> BCS-F25-M28 &nbsp;&nbsp; "
        "<span style='color:#8FA3BF'>Submitted to:</span> Prof. Shahzeb Iqbal<br>"
        "<span style='color:#8FA3BF'>Technology:</span> C++17, Qt Widgets, CMake. Dataset input: CSV files."));

    auto* row = new QHBoxLayout;
    row->setSpacing(14);
    row->addWidget(infoCard("Hoeffding Tree (online learning)",
        "A decision tree that learns from a <b>stream</b>: it never stores old records. Each leaf keeps statistics. "
        "Every <i>grace period</i> records it computes the <b>information gain</b> of each feature.<br><br>"
        "The <b>Hoeffding bound</b> &epsilon; = &radic;( R&sup2; ln(1/&delta;) / 2n ) says how many records are enough to be "
        "confident that the best feature is truly better than the second best. If gain<sub>best</sub> - gain<sub>second</sub> &gt; &epsilon; "
        "(or &epsilon; &lt; &tau;), the leaf becomes a split node.<br><br>"
        "<b>Library decision:</b> mlpack does provide a Hoeffding tree, but it needs Armadillo/BLAS and is hard to build with MinGW. "
        "Therefore the algorithm is implemented directly in our own class (HoeffdingTree.h/.cpp) - no dependency, fully explainable."));
    row->addWidget(infoCard("Heap priority queue",
        "Suspicious records become <b>alerts</b>. The alert manager stores them in <code>std::priority_queue</code>, "
        "a <b>binary max-heap</b> kept inside an array.<br><br>"
        "&bull; push: add at the end and sift up - O(log n)<br>"
        "&bull; top: the root has the highest risk - O(1)<br>"
        "&bull; pop: move the last item to the root and sift down - O(log n)<br><br>"
        "The risk score (0-100) is the leaf's estimated probability of 'suspicious'. Analysts review the highest-risk alert first."));
    row->addWidget(infoCard("Honest evaluation",
        "The program uses <b>test-then-train</b> (prequential) evaluation: every record is predicted first, compared with its true label, "
        "and only then used for learning.<br><br>"
        "Accuracy, precision, recall and F1 are shown <b>only</b> when the dataset contains labels, and always come from real predictions made by the tree. "
        "The optional demo CSV is <b>synthetic</b> and only meant for trying the interface - use NSL-KDD, UNSW-NB15 or CIC-IDS2017 for real results."));
    root->addLayout(row, 1);
}
