#include "DemoData.h"

#include <QFile>
#include <QTextStream>
#include <algorithm>
#include <cmath>
#include <random>

namespace DemoData {

bool generate(const QString& path, int rows, QString* error)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) *error = f.errorString();
        return false;
    }
    QTextStream out(&f);
    out << "duration,protocol_type,service,flag,src_bytes,dst_bytes,connection_count,"
           "error_rate,failed_logins,distinct_services,label\n";

    std::mt19937 rng(12345);
    auto uni = [&](double a, double b) { return std::uniform_real_distribution<double>(a, b)(rng); };
    auto logn = [&](double mu, double sigma) { return std::lognormal_distribution<double>(mu, sigma)(rng); };
    auto pick = [&](const QStringList& l) { return l.at(static_cast<int>(rng() % static_cast<unsigned>(l.size()))); };

    const QStringList proto = { "tcp", "tcp", "tcp", "udp", "icmp" };
    const QStringList svcNormal = { "http", "http", "http", "dns", "dns", "smtp", "ftp", "ssh" };
    const QStringList svcAny = { "http", "dns", "smtp", "ftp", "ssh", "telnet", "private", "other" };

    for (int i = 0; i < rows; ++i) {
        const double r = uni(0, 1);
        QString label = "normal";
        if (r > 0.70) label = r < 0.84 ? "dos" : (r < 0.92 ? "probe" : (r < 0.97 ? "r2l" : "u2r"));

        // 6% of attacks and 3% of normal records are deliberately "confusing" so accuracy is realistic
        const bool confusing = (label == "normal") ? uni(0, 1) < 0.03 : uni(0, 1) < 0.06;
        QString proto_, svc, flag;
        double duration, src, dst, conn, err, failed, distinct;

        if (label == "normal" || (confusing && label != "normal")) {
            proto_ = pick(proto); svc = pick(svcNormal); flag = uni(0, 1) < 0.95 ? "SF" : "REJ";
            duration = std::min(300.0, -std::log(1 - uni(0, 0.999)) * 3.0);
            src = logn(6.4, 1.0); dst = logn(7.8, 1.2);
            conn = 2 + uni(0, 18); err = std::abs(uni(-0.04, 0.08));
            failed = uni(0, 1) < 0.05 ? 1 : 0; distinct = 1 + static_cast<int>(uni(0, 3));
        } else if (label == "dos") {
            proto_ = pick({ "icmp", "tcp", "tcp" }); svc = pick(svcAny); flag = uni(0, 1) < 0.7 ? "S0" : "REJ";
            duration = uni(0, 0.5); src = logn(3.5, 1.0); dst = uni(0, 1) < 0.8 ? 0 : logn(3, 1);
            conn = 150 + uni(0, 350); err = uni(0.6, 1.0); failed = 0; distinct = 1 + static_cast<int>(uni(0, 4));
        } else if (label == "probe") {
            proto_ = pick({ "tcp", "tcp", "udp", "icmp" }); svc = pick(svcAny); flag = uni(0, 1) < 0.5 ? "REJ" : "S0";
            duration = uni(0, 2); src = logn(3.0, 0.8); dst = logn(2.0, 1.0);
            conn = 20 + uni(0, 100); err = uni(0.3, 0.8); failed = 0; distinct = 8 + static_cast<int>(uni(0, 22));
        } else if (label == "r2l") {
            proto_ = "tcp"; svc = pick({ "ftp", "ssh", "telnet", "smtp" }); flag = "SF";
            duration = 20 + uni(0, 280); src = logn(6.0, 0.8); dst = logn(6.5, 1.0);
            conn = 1 + uni(0, 10); err = uni(0, 0.1); failed = 2 + static_cast<int>(uni(0, 7)); distinct = 1;
        } else { // u2r
            proto_ = "tcp"; svc = pick({ "ssh", "telnet" }); flag = "SF";
            duration = 5 + uni(0, 120); src = logn(9.5, 0.8); dst = logn(4.0, 1.0);
            conn = 1 + uni(0, 6); err = uni(0, 0.05); failed = uni(0, 1) < 0.4 ? 1 : 0; distinct = 1;
        }
        out << QString::number(duration, 'f', 2) << ',' << proto_ << ',' << svc << ',' << flag << ','
            << static_cast<long long>(src) << ',' << static_cast<long long>(dst) << ','
            << static_cast<int>(conn) << ',' << QString::number(err, 'f', 3) << ','
            << static_cast<int>(failed) << ',' << static_cast<int>(distinct) << ',' << label << '\n';
    }
    return true;
}

} // namespace DemoData
