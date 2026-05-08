#pragma once
#include <QDoubleSpinBox>

// QDoubleSpinBox that displays values without trailing zeros:
//   1     -> "1"
//   1.5   -> "1.5"
//   1.25  -> "1.25"
// Combined with setSpecialValueText(" ") it also shows blank at minimum.
class CleanSpinBox : public QDoubleSpinBox
{
public:
    using QDoubleSpinBox::QDoubleSpinBox;

protected:
    QString textFromValue(double v) const override
    {
        QString s = QString::number(v, 'f', decimals());
        if (s.contains('.')) {
            while (s.endsWith('0')) s.chop(1);
            if (s.endsWith('.'))    s.chop(1);
        }
        return s;
    }
};
