#pragma once
#include <QString>

// Format a number with up to 2 decimals and strip trailing zeros.
//   10.0   -> "10"
//   10.5   -> "10.5"
//   10.55  -> "10.55"
//   10.123 -> "10.12"
inline QString fmtNum(double v)
{
    QString s = QString::number(v, 'f', 2);
    if (s.contains('.')) {
        while (s.endsWith('0')) s.chop(1);
        if (s.endsWith('.'))    s.chop(1);
    }
    return s;
}

inline QString fmtMoney(double v)
{
    return "$" + fmtNum(v);
}
