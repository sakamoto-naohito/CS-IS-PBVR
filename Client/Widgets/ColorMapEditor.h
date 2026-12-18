#ifndef COLORMAPEDITOR_H
#define COLORMAPEDITOR_H

#include <QDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QColorDialog>
#include <QStringList>
#include <array>

#include "Function.h"
#include "FunctionParser.h"
#include "ColorMap.h"

namespace Ui {
class ColorMapEditor;
}

class ColorMapEditor : public QDialog
{
    Q_OBJECT

public:
    explicit ColorMapEditor( QWidget *parent = nullptr );
    ~ColorMapEditor();
    void setDefaultColorMap( const QVector<QColor>& colors );
    QVector<QColor> getColorMap();
    // Preset タブに並ぶ色マップ名を表示順で返す。定義を読み込めない場合は空のリストを返す。
    static QStringList presetNames();
    // 指定した名前のプリセットの色を返す。該当する名前がない場合は空のリストを返す。
    static QVector<QColor> presetColors( const QString& name, bool* presetsAvailable = nullptr );
    static QString presetName( const QVector<QColor>& colors );
    enum class ExpressionError { NoError, Syntax, Undefined };
    // RGBの3式を全点で検証し、256点のカラーマップを生成する。
    static QVector<QColor> colorMapFromExpression( const std::array<QString, 3>& expressions, ExpressionError& error );
    // 整数RGBの制御点を受け取り、両端を補完した256点のカラーマップを返す。
    static QVector<QColor> colorMapFromControlPoints( QVector<QPair<float, QColor>> colorPoints );

private:
    Ui::ColorMapEditor *ui;
    void initialize();
    void initializePreset();
    void initializeFreeformCurve();
    void initializeExpression();
    void initializeControlPoints();
    static QList<QPair<QString, QVector<QColor>>> loadDefaultColorMap( const QString& filePath );

private:
    QVector<QColor> m_default_colors;


private slots:
    void onReset();
    void onTabChanged( int index );
    void onPresetColorMapDoubleClicked( int row, int column );
    void onDrawingColorDoubleClicked();
    void onExpressionChanged();
    void onNumberOfControlPointsChanged( int value );
    void onControlPointChanged();
};

#endif // COLORMAPEDITOR_H
