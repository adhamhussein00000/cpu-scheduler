// ===============================================
//  CPU Scheduling Simulator - GUI (Qt Widgets, works with Qt5 and Qt6)
// ===============================================
#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMainWindow>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "scheduler.h"

// ---------- Widget that draws the Gantt chart ----------
class GanttWidget : public QWidget {
public:
    explicit GanttWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(700, 110);
    }

    void setGantt(const std::vector<Seg>& g) {
        segs = g;
        int total = segs.empty() ? 0 : segs.back().end - segs.front().start;
        setFixedSize(std::max(700, 2 * margin + total * unit + 20), 110);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        p.setPen(Qt::black);
        if (segs.empty()) {
            p.drawText(rect(), Qt::AlignCenter, "Press 'Run' to see the Gantt chart");
            return;
        }
        const int top = 20, h = 50;
        int t0 = segs.front().start;
        for (const Seg& s : segs) {
            QRect r(margin + (s.start - t0) * unit, top, (s.end - s.start) * unit, h);
            p.setBrush(s.pid == -1 ? QColor(210, 210, 210)
                                   : QColor::fromHsv((s.pid * 47) % 360, 110, 245));
            p.setPen(Qt::black);
            p.drawRect(r);
            p.drawText(r, Qt::AlignCenter,
                       s.pid == -1 ? QString("Idle") : QString("P%1").arg(s.pid));
            p.drawText(QRect(r.left() - 15, top + h + 5, 30, 20), Qt::AlignCenter,
                       QString::number(s.start));
        }
        const Seg& last = segs.back();
        p.drawText(QRect(margin + (last.end - t0) * unit - 15, top + h + 5, 30, 20),
                   Qt::AlignCenter, QString::number(last.end));
    }

private:
    std::vector<Seg> segs;
    const int unit = 30;     // pixels per time unit
    const int margin = 20;
};

// ---------- Main window ----------
class MainWindow : public QMainWindow {
    QTableWidget* input;
    QTableWidget* results;
    QComboBox* algo;
    QSpinBox* quantum;
    QLabel* avgLabel;
    GanttWidget* gantt;

public:
    MainWindow() {
        setWindowTitle("CPU Scheduling Simulator");
        resize(900, 780);
        auto* central = new QWidget;
        setCentralWidget(central);
        auto* root = new QVBoxLayout(central);

        // --- input table ---
        root->addWidget(new QLabel("<b>1) Processes</b> (smaller priority number = higher priority)"));
        input = new QTableWidget(0, 3);
        input->setHorizontalHeaderLabels(QStringList() << "Arrival" << "Burst" << "Priority");
        input->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        root->addWidget(input, 2);

        auto* rowBtns = new QHBoxLayout;
        auto* addBtn = new QPushButton("Add process");
        auto* delBtn = new QPushButton("Remove selected");
        auto* sampleBtn = new QPushButton("Load sample data");
        rowBtns->addWidget(addBtn);
        rowBtns->addWidget(delBtn);
        rowBtns->addWidget(sampleBtn);
        rowBtns->addStretch();
        root->addLayout(rowBtns);

        // --- algorithm controls ---
        root->addWidget(new QLabel("<b>2) Algorithm</b>"));
        auto* ctrl = new QHBoxLayout;
        algo = new QComboBox;
        algo->addItems(QStringList() << "FCFS" << "SJF (Non-Preemptive)" << "SRTF (Preemptive SJF)"
                                     << "Priority (Non-Preemptive)" << "Priority (Preemptive)"
                                     << "Round Robin");
        quantum = new QSpinBox;
        quantum->setRange(1, 100);
        quantum->setValue(2);
        quantum->setEnabled(false);
        auto* runBtn = new QPushButton("Run");
        auto* cmpBtn = new QPushButton("Compare all");
        auto* recBtn = new QPushButton("Recommend best");
        ctrl->addWidget(algo);
        ctrl->addWidget(new QLabel("Quantum:"));
        ctrl->addWidget(quantum);
        ctrl->addWidget(runBtn);
        ctrl->addWidget(cmpBtn);
        ctrl->addWidget(recBtn);
        ctrl->addStretch();
        root->addLayout(ctrl);

        // --- Gantt chart ---
        root->addWidget(new QLabel("<b>3) Gantt chart</b>"));
        gantt = new GanttWidget;
        auto* scroll = new QScrollArea;
        scroll->setWidget(gantt);
        scroll->setMinimumHeight(150);
        root->addWidget(scroll, 1);

        // --- results ---
        root->addWidget(new QLabel("<b>4) Results</b>"));
        results = new QTableWidget(0, 7);
        results->setHorizontalHeaderLabels(QStringList() << "Process" << "Arrival" << "Burst"
                                                         << "Priority" << "Completion"
                                                         << "Turnaround" << "Waiting");
        results->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        results->setEditTriggers(QAbstractItemView::NoEditTriggers);
        root->addWidget(results, 2);
        avgLabel = new QLabel("Average Waiting Time: -    |    Average Turnaround Time: -");
        root->addWidget(avgLabel);

        // --- signals ---
        connect(addBtn, &QPushButton::clicked, this, [this] { addRow(); });
        connect(delBtn, &QPushButton::clicked, this, [this] {
            int r = input->currentRow();
            if (r < 0) r = input->rowCount() - 1;
            if (r >= 0) { input->removeRow(r); renumber(); }
        });
        connect(sampleBtn, &QPushButton::clicked, this, [this] { loadSample(); });
        connect(algo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int i) { quantum->setEnabled(i == 5); });
        connect(runBtn, &QPushButton::clicked, this, [this] { runSelected(); });
        connect(cmpBtn, &QPushButton::clicked, this, [this] { compareAll(false); });
        connect(recBtn, &QPushButton::clicked, this, [this] { compareAll(true); });

        loadSample();
    }

private:
    void renumber() {
        QStringList l;
        for (int i = 0; i < input->rowCount(); i++) l << QString("P%1").arg(i + 1);
        input->setVerticalHeaderLabels(l);
    }

    void addRow(int a = 0, int b = 1, int p = 1) {
        int r = input->rowCount();
        input->insertRow(r);
        input->setItem(r, 0, new QTableWidgetItem(QString::number(a)));
        input->setItem(r, 1, new QTableWidgetItem(QString::number(b)));
        input->setItem(r, 2, new QTableWidgetItem(QString::number(p)));
        renumber();
    }

    void loadSample() {
        input->setRowCount(0);
        int d[5][3] = {{0, 8, 3}, {1, 4, 1}, {2, 9, 4}, {3, 5, 2}, {4, 2, 5}};
        for (auto& row : d) addRow(row[0], row[1], row[2]);
    }

    // read + validate the input table
    bool readProcesses(std::vector<Process>& out) {
        out.clear();
        if (input->rowCount() == 0) {
            QMessageBox::warning(this, "Input error", "Add at least one process.");
            return false;
        }
        for (int r = 0; r < input->rowCount(); r++) {
            int v[3] = {0, 0, 0};
            for (int c = 0; c < 3; c++) {
                bool ok = false;
                QTableWidgetItem* it = input->item(r, c);
                if (it) v[c] = it->text().trimmed().toInt(&ok);
                if (!ok) {
                    QMessageBox::warning(this, "Input error",
                                         QString("P%1: all values must be whole numbers.").arg(r + 1));
                    return false;
                }
            }
            if (v[0] < 0 || v[1] < 1 || v[2] < 0) {
                QMessageBox::warning(this, "Input error",
                                     QString("P%1: arrival >= 0, burst >= 1, priority >= 0.").arg(r + 1));
                return false;
            }
            Process p;
            p.pid = r + 1;
            p.arrival = v[0];
            p.burst = v[1];
            p.priority = v[2];
            out.push_back(p);
        }
        return true;
    }

    static QTableWidgetItem* cell(const QString& text) {
        auto* it = new QTableWidgetItem(text);
        it->setTextAlignment(Qt::AlignCenter);
        return it;
    }

    void runSelected() {
        std::vector<Process> procs;
        if (!readProcesses(procs)) return;
        showResult(runAlgorithm(procs, algo->currentIndex() + 1, quantum->value()));
    }

    void showResult(const Result& res) {
        gantt->setGantt(res.gantt);
        results->setRowCount((int)res.procs.size());
        for (int i = 0; i < (int)res.procs.size(); i++) {
            const Process& p = res.procs[i];
            results->setItem(i, 0, cell(QString("P%1").arg(p.pid)));
            results->setItem(i, 1, cell(QString::number(p.arrival)));
            results->setItem(i, 2, cell(QString::number(p.burst)));
            results->setItem(i, 3, cell(QString::number(p.priority)));
            results->setItem(i, 4, cell(QString::number(p.completion)));
            results->setItem(i, 5, cell(QString::number(p.turnaround)));
            results->setItem(i, 6, cell(QString::number(p.waiting)));
        }
        avgLabel->setText(QString("<b>%1</b> &nbsp;&nbsp; Average Waiting Time: <b>%2</b> &nbsp;|&nbsp; "
                                  "Average Turnaround Time: <b>%3</b>")
                              .arg(QString::fromStdString(res.name))
                              .arg(res.avgWaiting, 0, 'f', 2)
                              .arg(res.avgTurnaround, 0, 'f', 2));
    }

    // recommendMode = false -> plain comparison table
    // recommendMode = true  -> also picks the best algorithm, explains why,
    //                          and shows its Gantt chart + results in the main window
    void compareAll(bool recommendMode) {
        std::vector<Process> procs;
        if (!readProcesses(procs)) return;
        Recommendation rec = recommend(procs, quantum->value());
        const std::vector<Result>& rs = rec.all;
        double bestW = 1e18, bestT = 1e18;
        for (const Result& r : rs) {
            bestW = std::min(bestW, r.avgWaiting);
            bestT = std::min(bestT, r.avgTurnaround);
        }
        if (recommendMode) showResult(rs[rec.bestIndex]);

        QDialog dlg(this);
        dlg.setWindowTitle(recommendMode ? "Recommended algorithm"
                                         : "Comparison of all algorithms (best values in green)");
        auto* lay = new QVBoxLayout(&dlg);
        if (recommendMode) {
            auto* msg = new QLabel(
                "<b>Recommended: " + QString::fromStdString(rs[rec.bestIndex].name).toHtmlEscaped() +
                "</b><br>" + QString::fromStdString(rec.reason).toHtmlEscaped());
            msg->setWordWrap(true);
            lay->addWidget(msg);
        }
        auto* t = new QTableWidget(6, 3);
        t->setHorizontalHeaderLabels(QStringList() << "Algorithm" << "Avg Waiting" << "Avg Turnaround");
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        for (int i = 0; i < 6; i++) {
            auto* name = cell(QString::fromStdString(rs[i].name));
            auto* w = cell(QString::number(rs[i].avgWaiting, 'f', 2));
            auto* tt = cell(QString::number(rs[i].avgTurnaround, 'f', 2));
            if (rs[i].avgWaiting <= bestW + 1e-9) { w->setBackground(QColor(198, 239, 206)); w->setForeground(Qt::black); }
            if (rs[i].avgTurnaround <= bestT + 1e-9) { tt->setBackground(QColor(198, 239, 206)); tt->setForeground(Qt::black); }
            if (recommendMode && i == rec.bestIndex) {
                QFont bold = name->font();
                bold.setBold(true);
                name->setFont(bold);
                name->setText(name->text() + "  (BEST)");
            }
            t->setItem(i, 0, name);
            t->setItem(i, 1, w);
            t->setItem(i, 2, tt);
        }
        lay->addWidget(t);
        dlg.resize(recommendMode ? 700 : 620, recommendMode ? 380 : 300);
        dlg.exec();
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}
