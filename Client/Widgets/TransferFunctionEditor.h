#ifndef TRANSFERFUNCTIONEDITOR_H
#define TRANSFERFUNCTIONEDITOR_H

#include <QDialog>
#include <QComboBox>
#include <QFileDialog>
#include <QJsonArray>
#include <QVector>
#include <QVariant>
#include <array>
#include <deque>
#include <optional>
#include <vector>

#include "WebSocketPair.h"

#include "ClientUtils.h"
#include "VariableEditor.h"
#include "ColorMapEditor.h"
#include "OpacityMapEditor.h"

#include "../../Shared/JsonKeys.h"
#include "../../Shared/TransferFunction.h"

namespace Ui
{
class TransferFunctionEditor;
}

class TransferFunctionEditor : public QDialog
{
    Q_OBJECT

public:
    explicit TransferFunctionEditor( WebSocketPair* websockets, QWidget *parent = nullptr );
    ~TransferFunctionEditor();
    void reset();
    void emitLegendTransferFunctionUpdate();

    enum class ColorMapPresetResult { Applied, NotApplied, Disabled, NotConnected, Unavailable, InvalidIndex, UnknownPreset };

    // 編集中の伝達関数の数を返す。
    int numberOfTransferFunctions() const;
    // 指定した伝達関数のカラーマップをプリセットに置き換えて Apply し、送信済みの設定への反映結果を返す。
    ColorMapPresetResult applyColorMapPreset( int index, const QString& presetName );

    enum class OpacityMapExpressionResult { Applied, NotApplied, Disabled, NotConnected, Unavailable, InvalidIndex, InvalidExpression, UndefinedValue };

    // 指定した伝達関数の不透明度マップを式の評価結果に置き換えて Apply し、送信済みの設定への反映結果を返す。
    // 反映結果とあわせて、送信済みの不透明度マップの最小値と最大値を minOpacity と maxOpacity に入れる。
    OpacityMapExpressionResult applyOpacityMapExpression( int index, const QString& expression, double& minOpacity, double& maxOpacity );

    enum class OpacityMapControlPointsResult { Applied, NotApplied, Disabled, NotConnected, Unavailable, InvalidIndex, InvalidPoints };

    // 指定した伝達関数の不透明度マップを、制御点（x と不透明度の組）を結んだ折れ線に置き換えて Apply し、送信済みの設定への反映結果を返す。
    // 反映結果とあわせて、送信済みの不透明度マップの最小値と最大値を minOpacity と maxOpacity に入れる。
    OpacityMapControlPointsResult applyOpacityMapControlPoints( int index, const QVector<QPair<double, double>>& points, double& minOpacity, double& maxOpacity );

    enum class RangeTarget { Color, Opacity };
    enum class RangeResult { Applied, NotApplied, Disabled, NotConnected, Unavailable, InvalidIndex, InvalidRange };

    // 送信済みの値の範囲の決め方と User Defined Min Max の値、および直近にサーバから届いた Server Side Min Max の値。
    struct RangeState
    {
        TransferFunction::RangeMode mode = TransferFunction::Unknown;
        double userMin = 0.0;
        double userMax = 0.0;
        double serverMin = 0.0;
        double serverMax = 0.0;
    };

    // 指定した伝達関数の色または不透明度について、値の範囲の決め方と最小・最大を設定して Apply し、送信済みの設定への反映結果を返す。
    // userMin と userMax は mode が UserRange の場合だけ使う。反映結果とあわせて、範囲の状態を state に入れる。
    RangeResult applyRange( int index, RangeTarget target, TransferFunction::RangeMode mode, double userMin, double userMax, RangeState& state );

    enum class VariableTarget { Color, Opacity };
    enum class VariableResult { Applied, NotApplied, Disabled, NotConnected, Unavailable, InvalidIndex, UnknownNumberOfVariables, InvalidExpression };

    // 指定した伝達関数の色または不透明度の変数（色や不透明度を決める量の式）を設定して Apply し、送信済みの設定への反映結果を返す。
    // 反映結果とあわせて、送信済みの設定の変数を sentVariable に入れる。
    VariableResult applyVariable( int index, VariableTarget target, const QString& variable, QString& sentVariable );

    // MCP用の適用結果を返す。送信済みの値は各出力引数に入れる。
    enum class McpApplyResult { Applied, NotApplied, InvalidExpression, SendFailed };
    bool canApplyMcpSettings() const;
    McpApplyResult applyNumber( int number, int& sentNumber );
    McpApplyResult applySynthesizer( RangeTarget target, const QString& expression, QString& sentExpression );
    McpApplyResult applyColorMap( int index, const QVector<QColor>& colors, QVector<QColor>& sentColors );
    QVariant sentSettings( bool includeMaps, bool includeHistograms, const QString& uuid, int timeStep ) const;
    // 現在の送信済み設定版を返す。設定が確定していなければ 0 を返す。
    quint64 sentRevision() const { return m_has_last_sent ? m_sent_revision : 0; }

    // サーバから届いたデータの成分数（変数の式に書ける q1〜qN の N）を保持する。
    void onUpdateNumberOfVector( const int numberOfVector );
    // データの成分数を返す。まだ届いていない場合は 0 以下を返す。
    int numberOfVariables() const;

    // 初回導通の集計を、登録されたボリュームと開始ステップに紐付ける。
    void setInitialParticleHistograms( const QString& uuid, int timeStep, const QJsonObject& payload );
    // 送信時の変数式を記録する。
    void recordParticleHistogramRequest( quint64 serial, int timeStep, const QString& uuid, const QString& requestId );
    // ID 付きの拒否応答があれば、ヒストグラムが送られない要求を待ち行列から除く。
    void rejectParticleHistogramRequest( const QString& requestId );
    // ヒストグラムの応答を要求の順序で受け付ける。
    void recordParticleHistogramReply( const QJsonObject& payload );
    // 既存のバイナリ取り込みで実読込ステップを確認できた要求を記録する。
    void confirmParticleHistogramData( quint64 serial, bool regenerated );
    // 適用済み設定と検証済みのヒストグラムから粒子数を返す。推定できなければ error に理由を返す。
    std::optional<qint64> estimateParticleNumber( const QString& uuid, int timeStep,
                                                 const kvs::Vec3& minCoords, const kvs::Vec3& maxCoords,
                                                 int particleLimit, QString& error ) const;

signals:
    void transferFunctionUpdate();
    void updateLastSentTransferFunction( TransferFunction* lastSentTransferFunction );

public slots:
    void onOperatorStateUpdate( const bool operatorState ); // true: 権限有り, false: 権限無し

    // NOTE:テキストソケット用
    void onReceiveTransferFunctionParameter( const QJsonObject& payload );
    void onReceiveRequestDataAtTransferFunctionParameter( const QJsonObject& payload );

    void onLoadParameter( const QString& filePath ); // KPI
    void onSaveParameter( const QString& filePath ); // KPI

private:
    enum class UpdateTarget { Color, Opacity, Both };

    Ui::TransferFunctionEditor *ui;

    WebSocketPair* m_web_sockets          = nullptr;

    bool m_is_operator                    = true;

    TransferFunction* m_transfer_function = nullptr;

    VariableEditor   m_variable_editor;
    ColorMapEditor   m_color_map_editor;
    OpacityMapEditor m_opacity_map_editor;

    TransferFunction m_last_sent_tf;
    bool m_has_last_sent = false;
    quint64 m_sent_revision = 0;
    TransferFunction m_legend_transfer_function;
    bool m_has_legend_transfer_function = false;
    int m_number_of_variables = 0; // データの成分数。サーバから届くまでは 0

    struct ParticleHistogram
    {
        std::string variable;
        TransferFunction::RangeMode mode = TransferFunction::Unknown;
        std::pair<double, double> binRange;
        std::vector<int> counts;
    };
    // 関数ごとに変数とヒストグラムの集計条件の変更を記録する。
    struct StatisticsRevision
    {
        quint64 variable = 0;
        quint64 histogram = 0;
    };
    using StatisticsRevisions = std::vector<std::array<StatisticsRevision, 2>>;
    StatisticsRevisions m_statistics_revisions;
    quint64 m_statistics_revision = 0;

    struct ParticleHistograms
    {
        QString uuid;
        int timeStep = -1;
        quint64 serial = 0;
        std::vector<ParticleHistogram> functions;
        QJsonArray data;
        StatisticsRevisions revisions;
        quint64 sentRevision = 0;
    };
    struct ParticleHistogramRequest
    {
        QString uuid;
        QString requestId;
        int timeStep;
        quint64 serial;
        std::vector<std::string> variables;
        StatisticsRevisions revisions;
        quint64 sentRevision = 0;
        bool regenerated = false;
        bool followsPendingReply = false;
    };
    bool m_particle_estimate_settings_available = false;
    std::deque<ParticleHistogramRequest> m_particle_histogram_requests;
    ParticleHistograms m_particle_histograms;
    ParticleHistograms m_particle_histogram_reply;
    ParticleHistograms m_particle_histogram_candidate;
    quint64 m_particle_histogram_requested = 0;
    quint64 m_particle_histogram_received = 0;
    bool m_particle_histogram_regenerated = false;

    // ヒストグラムとビン値域を応答から読み取る。ヒストグラムが欠落または不正な場合は、その関数のヒストグラムを空とする。
    static std::vector<ParticleHistogram> readParticleHistograms(
        const QJsonObject& payload, const std::vector<std::string>& variables );
    // テキストとバイナリの両方が揃ったときだけ集計を確定する。
    void confirmParticleHistograms();

    // 送信または初期化で確定した設定から、統計の有効性と送信済み設定を更新する。
    void updateSentSettings( const TransferFunction& settings );
    bool applyChanges();

    void updateUIFromUserInput( UpdateTarget target );
    void updateUIFromServer( UpdateTarget target );

    template <class F>
    void updateSelectedColorTransferFunction( QComboBox* combo, F&& func )
    {
        if( !m_transfer_function ) return;

        const int idx = combo->currentIndex();
        const int tfCount = static_cast<int>( m_transfer_function->count() );
        if( idx < 0 || idx >= tfCount ) return;

        auto& color = m_transfer_function->at( static_cast<size_t>( idx ) ).color;
        std::forward<F>(func)( color );
    }

    template <class F>
    void updateSelectedOpacityTransferFunction( QComboBox* combo, F&& func )
    {
        if( !m_transfer_function ) return;

        const int idx = combo->currentIndex();
        const int tfCount = static_cast<int>( m_transfer_function->count() );
        if( idx < 0 || idx >= tfCount ) return;

        auto& opacity = m_transfer_function->at( static_cast<size_t>( idx ) ).opacity;
        std::forward<F>(func)( opacity );
    }

private slots:
    void onNumberOfTransferFunctionValueChanged( const int numberOfTransferFunction );
    // Color
    void onColorSynthesizerChanged( const QString &colorSynthesizer );
    void onColorComboBoxChanged();
    void onColorFunctionVariableChanged( const QString &colorFunctionVariable );
    void onColorFunctionVariableEditorClicked();
    void onColorRangeModeRadioButtonClicked();
    void onColorUserDefinedMinChanged( const double colorUserDefinedMin );
    void onColorUserDefinedMaxChanged( const double colorUserDefinedMax );
    void onColorMapEditorClicked();

    // Opacity
    void onOpacitySynthesizerChanged( const QString &opacitySynthesizer );
    void onOpacityComboBoxChanged();
    void onOpacityFunctionVariableChanged( const QString &opacityFunctionVariable );
    void onOpacityRangeModeRadioButtonClicked();
    void onOpacityFunctionVariableEditorClicked();
    void onOpacityUserDefinedMinChanged( const double opacityUserDefinedMin );
    void onOpacityUserDefinedMaxChanged( const double opacityUserDefinedMax );
    void onOpacityMapEditorClicked();

    void onExport();
    void onImport();
    void onApply();
};

#endif // TRANSFERFUNCTIONEDITOR_H
