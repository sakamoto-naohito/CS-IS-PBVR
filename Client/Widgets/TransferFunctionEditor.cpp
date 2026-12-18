#include "TransferFunctionEditor.h"
#include "ui_TransferFunctionEditor.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
#include <QtGlobal>
#include <QFileInfo>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QThread>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <random>
#include "../../Server/FunctionParser/ExpressionConverter.h"
#include "../../Server/FunctionParser/ReversePolishNotation.h"
#include "../../Shared/TransferFunctionFile.h"

TransferFunctionEditor::TransferFunctionEditor( WebSocketPair* websockets, QWidget *parent )
    : QDialog( parent )
    , ui( new Ui::TransferFunctionEditor )
    , m_web_sockets( websockets )
    , m_is_operator( false )
    , m_transfer_function( new TransferFunction() )
{
    ui->setupUi(this);

    // FIXME:旧サーバ(WebSocket対応前)のサーバで伝達関数が17を以上になるとクラッシュする不具合があった記憶があります
    ui->numberOfTransferFunctionSpinBox->setMaximum( TransferFunctionFile::MaximumCount );

    ui->colorMap  ->setColors( toQVectorColors( std::vector<kvs::RGBColor>( 256, kvs::RGBColor( 0, 0, 0 ) ) ) );
    ui->opacityMap->setOpacities( toQVectorOpacities( std::vector<float>( 256, 0 ) ) );

    connect( ui->numberOfTransferFunctionSpinBox        , &QSpinBox::valueChanged        , this, &TransferFunctionEditor::onNumberOfTransferFunctionValueChanged );

    connect( ui->colorSynthesizerLineEdit               , &QLineEdit::textChanged        , this, &TransferFunctionEditor::onColorSynthesizerChanged );
    connect( ui->colorFunctionComboBox                  , &QComboBox::currentIndexChanged, this, &TransferFunctionEditor::onColorComboBoxChanged );
    connect( ui->colorFunctionVariableLineEdit          , &QLineEdit::textChanged        , this, &TransferFunctionEditor::onColorFunctionVariableChanged );
    connect( ui->colorFunctionVariableEditorPushButton  , &QPushButton::clicked          , this, &TransferFunctionEditor::onColorFunctionVariableEditorClicked );
    connect( ui->colorUserDefinedMinMaxRadioButton      , &QRadioButton::clicked         , this, &TransferFunctionEditor::onColorRangeModeRadioButtonClicked );
    connect( ui->colorServerSideMinMaxRadioButton       , &QRadioButton::clicked         , this, &TransferFunctionEditor::onColorRangeModeRadioButtonClicked );
    connect( ui->colorUserDefinedMinDoubleSpinBox       , &QDoubleSpinBox::valueChanged  , this, &TransferFunctionEditor::onColorUserDefinedMinChanged );
    connect( ui->colorUserDefinedMaxDoubleSpinBox       , &QDoubleSpinBox::valueChanged  , this, &TransferFunctionEditor::onColorUserDefinedMaxChanged );
    connect( ui->colorMapEditPushButton                 , &QPushButton::clicked          , this, &TransferFunctionEditor::onColorMapEditorClicked );

    connect( ui->opacitySynthesizerLineEdit             , &QLineEdit::textChanged        , this, &TransferFunctionEditor::onOpacitySynthesizerChanged );
    connect( ui->opacityFunctionComboBox                , &QComboBox::currentIndexChanged, this, &TransferFunctionEditor::onOpacityComboBoxChanged );
    connect( ui->opacityFunctionVariableLineEdit        , &QLineEdit::textChanged        , this, &TransferFunctionEditor::onOpacityFunctionVariableChanged );
    connect( ui->opacityFunctionVariableEditorPushButton, &QPushButton::clicked          , this, &TransferFunctionEditor::onOpacityFunctionVariableEditorClicked );
    connect( ui->opacityUserDefinedMinMaxRadioButton    , &QRadioButton::clicked         , this, &TransferFunctionEditor::onOpacityRangeModeRadioButtonClicked );
    connect( ui->opacityServerSideMinMaxRadioButton     , &QRadioButton::clicked         , this, &TransferFunctionEditor::onOpacityRangeModeRadioButtonClicked );
    connect( ui->opacityUserDefinedMinDoubleSpinBox     , &QDoubleSpinBox::valueChanged  , this, &TransferFunctionEditor::onOpacityUserDefinedMinChanged );
    connect( ui->opacityUserDefinedMaxDoubleSpinBox     , &QDoubleSpinBox::valueChanged  , this, &TransferFunctionEditor::onOpacityUserDefinedMaxChanged );
    connect( ui->opacityMapEditPushButton               , &QPushButton::clicked          , this, &TransferFunctionEditor::onOpacityMapEditorClicked );

    connect( ui->exportPushButton                       , &QPushButton::clicked          , this, &TransferFunctionEditor::onExport );
    connect( ui->importPushButton                       , &QPushButton::clicked          , this, &TransferFunctionEditor::onImport );
    connect( ui->applyPushButton                        , &QPushButton::clicked          , this, &TransferFunctionEditor::onApply );
}

TransferFunctionEditor::~TransferFunctionEditor()
{
    delete ui;
}

void TransferFunctionEditor::emitLegendTransferFunctionUpdate()
{
    if( !m_has_legend_transfer_function ) { return; }
    emit updateLastSentTransferFunction( &m_legend_transfer_function );
}

void TransferFunctionEditor::reset()
{
    m_has_last_sent = false;
    m_statistics_revisions.clear();
    ui->numberOfTransferFunctionSpinBox->setValue( 0 );
    ui->colorSynthesizerLineEdit  ->clear();
    ui->opacitySynthesizerLineEdit->clear();
    m_has_legend_transfer_function = false;
    m_particle_estimate_settings_available = false;
    m_particle_histogram_requests.clear();
    m_particle_histograms = {};
    m_particle_histogram_reply = {};
    m_particle_histogram_candidate = {};
    m_particle_histogram_requested = 0;
    m_particle_histogram_received = 0;
    m_particle_histogram_regenerated = false;
}

// 初回導通のヒストグラムを開始ステップの集計として登録する。
void TransferFunctionEditor::setInitialParticleHistograms(
    const QString& uuid, int timeStep, const QJsonObject& payload )
{
    const auto synthesis = payload.value( QString::fromUtf8( Protocol::Key::OpacitySynthesizer ) );
    m_particle_estimate_settings_available = !uuid.isEmpty() && m_has_last_sent && synthesis.isString() &&
        payload.value( QString::fromUtf8( Protocol::Key::Data ) ).isArray();
    const auto data = payload.value( QString::fromUtf8( Protocol::Key::Data ) );
    m_particle_histograms = {};
    if( m_has_last_sent && !uuid.isEmpty() && data.isArray() )
        m_particle_histograms = { uuid, timeStep, 0, readParticleHistograms( payload, {} ),
                                  data.toArray(), m_statistics_revisions, sentRevision() };
    m_particle_histogram_requests.clear();
    m_particle_histogram_reply = {};
    m_particle_histogram_candidate = {};
    m_particle_histogram_requested = 0;
    m_particle_histogram_received = 0;
    m_particle_histogram_regenerated = false;
}

// CS サーバへ送った要求と、その時点で適用済みの変数式を保持する。
void TransferFunctionEditor::recordParticleHistogramRequest(
    quint64 serial, int timeStep, const QString& uuid, const QString& requestId )
{
    if( !m_particle_estimate_settings_available ) return;
    ParticleHistogramRequest request{ uuid, requestId, timeStep, serial, {}, m_statistics_revisions, sentRevision() };
    request.followsPendingReply = !m_particle_histogram_requests.empty();
    for( std::size_t i = 0; i < m_last_sent_tf.count(); ++i )
        request.variables.push_back( m_last_sent_tf.at( i ).opacity.variable );
    m_particle_histogram_requests.push_back( std::move( request ) );
    m_particle_histogram_requested = serial;
}

// ID 付きの拒否応答にはヒストグラムが付かないため、対応する待機だけを取り除く。
void TransferFunctionEditor::rejectParticleHistogramRequest( const QString& requestId )
{
    if( requestId.isEmpty() ) return;
    const auto request = std::find_if( m_particle_histogram_requests.begin(), m_particle_histogram_requests.end(),
        [&]( const ParticleHistogramRequest& pending ) { return pending.requestId == requestId; } );
    if( request == m_particle_histogram_requests.end() ) return;
    if( request->followsPendingReply )
    {
        // 先行応答が欠落していると、拒否通知の前に届いた統計の帰属を確定できない。
        m_particle_estimate_settings_available = false;
        m_particle_histogram_requests.clear();
        m_particle_histogram_reply = {};
        m_particle_histogram_candidate = {};
        return;
    }
    m_particle_histogram_requests.erase( request );
}

// 順序が保証される同じテキストソケット上のヒストグラムの応答を、最古の未受信要求に紐付ける。
void TransferFunctionEditor::recordParticleHistogramReply( const QJsonObject& payload )
{
    if( m_particle_histogram_requests.empty() ) return;
    auto request = std::move( m_particle_histogram_requests.front() );
    m_particle_histogram_requests.pop_front();
    m_particle_histogram_reply = { request.uuid, request.timeStep, request.serial,
                                   readParticleHistograms( payload, request.variables ),
                                   payload.value( QString::fromUtf8( Protocol::Key::Data ) ).toArray(),
                                   std::move( request.revisions ), request.sentRevision };
    if( request.regenerated && request.serial > m_particle_histograms.serial &&
        request.serial > m_particle_histogram_candidate.serial )
        m_particle_histogram_candidate = m_particle_histogram_reply;
    confirmParticleHistograms();
}

// 対象ボリュームとステップが一致したバイナリ取り込みを記録する。
void TransferFunctionEditor::confirmParticleHistogramData( quint64 serial, bool regenerated )
{
    m_particle_histogram_received = serial;
    m_particle_histogram_regenerated = regenerated;
    if( regenerated )
    {
        const auto request = std::find_if( m_particle_histogram_requests.begin(), m_particle_histogram_requests.end(),
            [serial]( const ParticleHistogramRequest& pending ) { return pending.serial == serial; } );
        if( request != m_particle_histogram_requests.end() ) request->regenerated = true;
    }
    confirmParticleHistograms();
}

// キャッシュ済み粒子の応答では、すでに確定した集計条件を保持する。
void TransferFunctionEditor::confirmParticleHistograms()
{
    if( m_particle_histogram_regenerated && m_particle_histogram_received == m_particle_histogram_reply.serial &&
        m_particle_histogram_received > m_particle_histograms.serial &&
        m_particle_histogram_received > m_particle_histogram_candidate.serial )
        m_particle_histogram_candidate = m_particle_histogram_reply;

    // テキストが揃うまでは先行応答の欠落を判別できず、FIFO の対応は暫定扱いとする。
    if( m_particle_histogram_requests.empty() && m_particle_histogram_candidate.serial > m_particle_histograms.serial )
    {
        m_particle_histograms = std::move( m_particle_histogram_candidate );
        m_particle_histogram_candidate = {};
    }
}

// 不透明度関数ごとに、集計時の変数式、値域モード、ビン値域、ヒストグラムを読み取る。
std::vector<TransferFunctionEditor::ParticleHistogram> TransferFunctionEditor::readParticleHistograms(
    const QJsonObject& payload, const std::vector<std::string>& variables )
{
    const auto data = payload.value( QString::fromUtf8( Protocol::Key::Data ) ).toArray();
    std::vector<ParticleHistogram> histograms( data.size() );
    const double invalid = std::numeric_limits<double>::quiet_NaN();
    for( qsizetype i = 0; i < data.size(); ++i )
    {
        const auto item = data.at( i ).toObject();
        auto& histogram = histograms[i];
        histogram.variable = variables.empty() ?
            item.value( QString::fromUtf8( Protocol::Key::OpacityVariable ) ).toString().toStdString() :
            ( static_cast<std::size_t>( i ) < variables.size() ? variables[i] : std::string{} );
        histogram.mode = static_cast<TransferFunction::RangeMode>(
            item.value( QString::fromUtf8( Protocol::Key::OpacityRangeMode ) ).toInt() );
        const bool userRange = histogram.mode == TransferFunction::UserRange;
        histogram.binRange = {
            item.value( QString::fromUtf8( userRange ? Protocol::Key::OpacityUserRangeMin :
                                                     Protocol::Key::OpacityServerRangeMin ) ).toDouble( invalid ),
            item.value( QString::fromUtf8( userRange ? Protocol::Key::OpacityUserRangeMax :
                                                     Protocol::Key::OpacityServerRangeMax ) ).toDouble( invalid )
        };
        const auto counts = item.value( QString::fromUtf8( Protocol::Key::OpacityHistogram ) ).toArray();
        if( counts.size() != TransferFunctionFile::Resolution ) continue;
        for( const auto count : counts )
            histogram.counts.push_back( count.toInt( -1 ) );
    }
    return histograms;
}

// 適用済みの不透明度を合成し、CS 生成時の密度を近似して粒子数を返す。
std::optional<qint64> TransferFunctionEditor::estimateParticleNumber(
    const QString& uuid, int timeStep, const kvs::Vec3& minCoords, const kvs::Vec3& maxCoords,
    int particleLimit, QString& error ) const
{
    const auto fail = [&error]( const char* message ) -> std::optional<qint64> {
        error = QString::fromLatin1( message );
        return {};
    };
    if( !m_particle_estimate_settings_available )
        return fail( "The applied transfer function is unavailable." );
    if( m_particle_histogram_requested != m_particle_histogram_received ||
        m_particle_histogram_requested != m_particle_histogram_reply.serial ||
        m_particle_histograms.uuid != uuid || m_particle_histograms.timeStep != timeStep )
        return fail( "The opacity histograms could not be confirmed for the current volume and time step." );

    double volume = 1.0;
    double maxExtent = 0.0;
    for( int axis = 0; axis < 3; ++axis )
    {
        const double extent = double( maxCoords[axis] ) - minCoords[axis];
        if( !std::isfinite( extent ) || extent <= 0.0 )
            return fail( "The original volume bounds do not define a finite positive volume." );
        volume *= extent;
        maxExtent = std::max( maxExtent, extent );
    }
    if( particleLimit <= 0 ) return fail( "The applied particle limit is unavailable." );

    // 固定の視野角 45 度、中心までの距離 12、正規化倍率 6 / maxExtent、ビューポート幅 620。
    const double pixelLength = 2.0 * 12.0 * std::tan( std::acos( -1.0 ) / 8.0 ) * ( maxExtent / 6.0 ) / 620.0;
    const double samplingStep = 0.1 * maxExtent; // CS の ExtraOpacityFactor は 1。
    const double referenceOpacity = -std::log1p( -0.98 );
    const double baseline = referenceOpacity * volume / ( pixelLength * pixelLength * samplingStep );
    if( !std::isfinite( baseline ) || baseline <= 0.0 )
        return fail( "The reference particle count is outside the supported range." );
    const double subpixelLevel = std::round( std::clamp( std::sqrt( particleLimit / baseline ), 1.0, 12.0 ) );
    const double subpixelLength = pixelLength / subpixelLevel;
    const double inverseSampleVolume = 1.0 / ( subpixelLength * subpixelLength * samplingStep );
    const double saturationOpacity = -std::expm1( -samplingStep / subpixelLength );
    if( !std::isfinite( inverseSampleVolume ) )
        return fail( "The particle density is outside the supported range." );

    // クライアントの構文検査を通してから、CS 生成と同じ演算子・関数で合成する。
    auto expression = QString::fromStdString( m_last_sent_tf.opacitySynthesizer() );
    expression.remove( QLatin1Char( ' ' ) );
    const QRegularExpression opacityName( QStringLiteral( R"(\b[Oa]([1-9][0-9]*)\b)" ) );
    const QRegularExpression scalarName( QStringLiteral( R"(\b(?:q[0-9]+|[xyzXYZ])\b)" ) );
    if( expression.contains( scalarName ) ||
        VariableEditor::checkExpression( QString( expression ).replace( opacityName, QStringLiteral( "q\\1" ) ),
                                         static_cast<int>( m_last_sent_tf.count() ) ) != VariableEditor::ExpressionError::NoError )
        return fail( "The opacity synthesis expression is invalid." );

    FuncParser::ExpressionTokenizer tokenizer;
    tokenizer.tokenizeString( expression.replace( QLatin1Char( 'O' ), QLatin1Char( 'a' ) ).toStdString() );
    FuncParser::ExpressionConverter tokens;
    tokens.convertExpToken( tokenizer.m_exp_token );
    if( tokens.token_array.empty() || tokens.token_array.size() > 128 || tokens.token_array.back() != END )
        return fail( "The opacity synthesis expression could not be evaluated." );

    std::vector<bool> referenced( m_last_sent_tf.count(), false );
    int depth = 0;
    for( std::size_t token = 0; token + 1 < tokens.token_array.size(); ++token )
    {
        const int operation = tokens.token_array[token];
        if( operation == VARIABLE )
        {
            const auto index = static_cast<std::size_t>( tokens.var_array[token] - A1 );
            if( index >= referenced.size() ) return fail( "The opacity synthesis references an unknown function." );
            referenced[index] = true;
        }
        if( operation == VALUE || operation == VARIABLE ) ++depth;
        else if( ( operation >= PLUS && operation <= POW ) || ( operation >= SIGMOID && operation <= MAX ) )
        {
            if( depth < 2 ) return fail( "The opacity synthesis expression could not be evaluated." );
            --depth;
        }
        else if( operation != COMMA && ( operation < MINUSF || operation > RECTFUNC || depth < 1 ) )
            return fail( "The opacity synthesis expression could not be evaluated." );
    }
    if( depth != 1 )
        return fail( "The opacity synthesis expression could not be evaluated." );
    std::array<float, NUMVAR> values{};
    FuncParser::ReversePolishNotation synthesis;
    synthesis.setExpToken( tokens.token_array.data() );
    synthesis.setVariableName( tokens.var_array.data() );
    synthesis.setNumber( tokens.value_array.data() );
    synthesis.setVariableValue( values.data() );

    const auto& histograms = m_particle_histograms.functions;
    struct ScalarGroup
    {
        const ParticleHistogram* distribution;
        double total;
    };
    std::vector<ScalarGroup> groups;
    std::vector<std::size_t> groupByFunction( m_last_sent_tf.count() );
    std::vector<std::vector<float>> opacityByBin( m_last_sent_tf.count() );
    for( std::size_t i = 0; i < m_last_sent_tf.count(); ++i )
    {
        if( !referenced[i] ) continue;
        const auto& applied = m_last_sent_tf.at( i ).opacity;
        if( i >= histograms.size() || histograms[i].counts.empty() )
            return fail( "A referenced opacity function has no valid histogram." );
        const auto& histogram = histograms[i];
        const bool userRange = applied.rangeMode == TransferFunction::UserRange;
        const std::pair<double, double> mapRange = userRange ? std::make_pair(
            double( static_cast<float>( applied.userDefinedMinMax.first ) ),
            double( static_cast<float>( applied.userDefinedMinMax.second ) ) ) : histogram.binRange;
        if( histogram.variable.empty() || applied.variable != histogram.variable || applied.rangeMode != histogram.mode ||
            ( !userRange && histogram.mode != TransferFunction::ServerSide ) ||
            ( userRange && mapRange != histogram.binRange ) )
            return fail( "A referenced opacity function has different histogram settings." );

        const auto [binMin, binMax] = histogram.binRange;
        if( !std::isfinite( binMin ) || !std::isfinite( binMax ) || binMax < binMin ||
            std::any_of( histogram.counts.begin(), histogram.counts.end(), []( int count ) { return count < 0; } ) )
            return fail( "A referenced opacity histogram contains an invalid range or count." );
        const double total = std::accumulate( histogram.counts.begin(), histogram.counts.end(), 0.0 );
        if( total == 0.0 ) return fail( "A referenced opacity histogram has zero total frequency." );
        if( applied.map.empty() ||
            !std::all_of( applied.map.begin(), applied.map.end(), []( float value ) { return std::isfinite( value ); } ) )
            return fail( "A referenced opacity map is unavailable or invalid." );

        // 同じ変数式には先頭の参照関数の分布を使い、各マップを同じスカラー値で引く。
        const auto shared = std::find_if( groups.begin(), groups.end(), [&]( const ScalarGroup& group ) {
            return group.distribution->variable == histogram.variable;
        } );
        groupByFunction[i] = static_cast<std::size_t>( shared - groups.begin() );
        if( shared == groups.end() ) groups.push_back( { &histogram, total } );
        const auto& distribution = *groups[groupByFunction[i]].distribution;
        const auto [distributionMin, distributionMax] = distribution.binRange;
        const auto [mapMin, mapMax] = mapRange;
        const auto binCount = distribution.counts.size();
        const auto last = applied.map.size() - 1;
        for( std::size_t bin = 0; bin < binCount; ++bin )
        {
            // サーバはビン数 B で階級を分け、上端の階級 B を最終ビンに含める。
            // ヒストグラムの各ビンの中点を代表値とし、マップの値域外では端点の不透明度を使う。
            const double scalar = distributionMin + ( distributionMax - distributionMin ) * ( bin + 0.5 ) / binCount;
            double opacity = applied.map.front();
            if( scalar > mapMin )
            {
                const double index = scalar >= mapMax ? double( last ) :
                    ( scalar - mapMin ) / ( mapMax - mapMin ) * last;
                const auto left = static_cast<std::size_t>( index );
                const auto right = std::min( left + 1, last );
                opacity = applied.map[left] + ( double( applied.map[right] ) - applied.map[left] ) * ( index - left );
            }
            opacityByBin[i].push_back( static_cast<float>( opacity ) );
        }
    }

    double meanDensity = 0.0;
    std::vector<std::size_t> bins( groups.size() );
    const auto accumulateDensity = [&]( double weight ) {
        for( std::size_t i = 0; i < referenced.size(); ++i )
        {
            if( referenced[i] ) values[A1 + i] = opacityByBin[i][bins[groupByFunction[i]]];
        }
        const float evaluated = synthesis.eval();
        if( !std::isfinite( evaluated ) ) return false;
        const double opacity = std::clamp( double( evaluated ), 0.0, 1.0 );
        const double densityFactor = opacity < saturationOpacity ? -std::log1p( -opacity ) : referenceOpacity;
        meanDensity += weight * densityFactor * inverseSampleVolume;
        return true;
    };

    // 変数式が二つまでは全組み合わせを積分し、三つ以上は固定シードで標本を取る。
    if( groups.size() <= 2 )
    {
        const auto integrate = [&]( const auto& self, std::size_t index, double weight ) -> bool {
            if( index == groups.size() ) return accumulateDensity( weight );
            const auto& group = groups[index];
            const auto& counts = group.distribution->counts;
            for( std::size_t bin = 0; bin < counts.size(); ++bin )
            {
                if( counts[bin] == 0 ) continue;
                bins[index] = bin;
                if( !self( self, index + 1, weight * counts[bin] / group.total ) ) return false;
            }
            return true;
        };
        if( !integrate( integrate, 0, 1.0 ) )
            return fail( "The opacity synthesis produced a non-finite value." );
    }
    else
    {
        std::vector<std::discrete_distribution<std::size_t>> distributions;
        for( const auto& group : groups )
            distributions.emplace_back( group.distribution->counts.begin(), group.distribution->counts.end() );
        std::mt19937 engine( 0 );
        constexpr int sampleCount = 100000;
        for( int sample = 0; sample < sampleCount; ++sample )
        {
            for( std::size_t i = 0; i < distributions.size(); ++i ) bins[i] = distributions[i]( engine );
            if( !accumulateDensity( 1.0 / sampleCount ) )
                return fail( "The opacity synthesis produced a non-finite value." );
        }
    }

    const double estimated = std::round( meanDensity * volume );
    if( !std::isfinite( estimated ) || estimated < 0.0 || estimated >= 0x1p63 )
        return fail( "The estimated particle count is outside the signed 64-bit range." );
    return static_cast<qint64>( estimated );
}

// 編集中の伝達関数の数を返す。
int TransferFunctionEditor::numberOfTransferFunctions() const
{
    return m_transfer_function ? static_cast<int>( m_transfer_function->count() ) : 0;
}

// 指定した伝達関数のカラーマップをプリセットに置き換えて Apply し、送信済みの設定への反映結果を返す。
TransferFunctionEditor::ColorMapPresetResult TransferFunctionEditor::applyColorMapPreset( const int index, const QString& presetName )
{
    Q_ASSERT( QThread::currentThread() == thread() );
    if( !m_web_sockets || !m_web_sockets->isConnected() ) return ColorMapPresetResult::NotConnected;
    // 初回導通でサーバから伝達関数を受信するまでは、適用する対象がない。
    if( !m_transfer_function || !m_has_last_sent || !m_has_legend_transfer_function || m_transfer_function->count() == 0 )
        return ColorMapPresetResult::Unavailable;
    if( !m_is_operator || !ui->applyPushButton->isEnabled() ) return ColorMapPresetResult::Disabled;
    if( index < 0 || index >= static_cast<int>( m_transfer_function->count() ) ) return ColorMapPresetResult::InvalidIndex;

    const QVector<QColor> colors = ColorMapEditor::presetColors( presetName );
    if( colors.isEmpty() ) return ColorMapPresetResult::UnknownPreset;

    // Color Map Editor でプリセットを選んだ場合と同じく、編集中の設定に反映してから Apply する。
    m_transfer_function->at( static_cast<std::size_t>( index ) ).color.map = toStdVectorColors( colors );
    updateUIFromUserInput( UpdateTarget::Color );
    onApply();

    // 送信済みの設定を読み戻し、対象のカラーマップが指定のプリセットと一致するか確認する。
    if( index >= static_cast<int>( m_last_sent_tf.count() ) ) return ColorMapPresetResult::NotApplied;
    const auto& sentColorMap = m_last_sent_tf.at( static_cast<std::size_t>( index ) ).color.map;
    return toQVectorColors( sentColorMap ) == colors ? ColorMapPresetResult::Applied : ColorMapPresetResult::NotApplied;
}

// 指定した伝達関数の不透明度マップを式の評価結果に置き換えて Apply し、送信済みの設定への反映結果を返す。
// 反映結果とあわせて、送信済みの不透明度マップの最小値と最大値を minOpacity と maxOpacity に入れる。
TransferFunctionEditor::OpacityMapExpressionResult TransferFunctionEditor::applyOpacityMapExpression(
    const int index, const QString& expression, double& minOpacity, double& maxOpacity )
{
    Q_ASSERT( QThread::currentThread() == thread() );
    if( !m_web_sockets || !m_web_sockets->isConnected() ) return OpacityMapExpressionResult::NotConnected;
    // 初回導通でサーバから伝達関数を受信するまでは、適用する対象がない。
    if( !m_transfer_function || !m_has_last_sent || !m_has_legend_transfer_function || m_transfer_function->count() == 0 )
        return OpacityMapExpressionResult::Unavailable;
    if( !m_is_operator || !ui->applyPushButton->isEnabled() ) return OpacityMapExpressionResult::Disabled;
    if( index < 0 || index >= static_cast<int>( m_transfer_function->count() ) ) return OpacityMapExpressionResult::InvalidIndex;

    auto expressionError = OpacityMapEditor::ExpressionError::NoError;
    const QVector<float> opacities = OpacityMapEditor::opacityMapFromExpression( expression, &expressionError );
    if( expressionError == OpacityMapEditor::ExpressionError::Undefined ) return OpacityMapExpressionResult::UndefinedValue;
    if( expressionError != OpacityMapEditor::ExpressionError::NoError || opacities.isEmpty() ) return OpacityMapExpressionResult::InvalidExpression;

    // Opacity Map Editor の Expression タブで式を入力した場合と同じく、編集中の設定に反映してから Apply する。
    m_transfer_function->at( static_cast<std::size_t>( index ) ).opacity.map = toStdVectorOpacities( opacities );
    updateUIFromUserInput( UpdateTarget::Opacity );
    onApply();

    // 送信済みの設定を読み戻し、対象の不透明度マップが式の評価結果と一致するか確認する。
    if( index >= static_cast<int>( m_last_sent_tf.count() ) ) return OpacityMapExpressionResult::NotApplied;
    const auto& sentOpacityMap = m_last_sent_tf.at( static_cast<std::size_t>( index ) ).opacity.map;
    if( sentOpacityMap.empty() ) return OpacityMapExpressionResult::NotApplied;
    const auto sentRange = std::minmax_element( sentOpacityMap.begin(), sentOpacityMap.end() );
    minOpacity = *sentRange.first;
    maxOpacity = *sentRange.second;

    // onApply() の差分判定と同じ許容差で比較する。
    bool same = sentOpacityMap.size() == static_cast<std::size_t>( opacities.size() );
    for( std::size_t i = 0; same && i < sentOpacityMap.size(); ++i )
    {
        const double sent = sentOpacityMap[i];
        const double expected = opacities.at( static_cast<qsizetype>( i ) );
        same = std::abs( sent - expected ) <= 1e-7;
    }
    return same ? OpacityMapExpressionResult::Applied : OpacityMapExpressionResult::NotApplied;
}

// 指定した伝達関数の不透明度マップを、制御点（x と不透明度の組）を結んだ折れ線に置き換えて Apply し、送信済みの設定への反映結果を返す。
// 反映結果とあわせて、送信済みの不透明度マップの最小値と最大値を minOpacity と maxOpacity に入れる。
TransferFunctionEditor::OpacityMapControlPointsResult TransferFunctionEditor::applyOpacityMapControlPoints(
    const int index, const QVector<QPair<double, double>>& points, double& minOpacity, double& maxOpacity )
{
    Q_ASSERT( QThread::currentThread() == thread() );
    if( !m_web_sockets || !m_web_sockets->isConnected() ) return OpacityMapControlPointsResult::NotConnected;
    // 初回導通でサーバから伝達関数を受信するまでは、適用する対象がない。
    if( !m_transfer_function || !m_has_last_sent || !m_has_legend_transfer_function || m_transfer_function->count() == 0 )
        return OpacityMapControlPointsResult::Unavailable;
    if( !m_is_operator || !ui->applyPushButton->isEnabled() ) return OpacityMapControlPointsResult::Disabled;
    if( index < 0 || index >= static_cast<int>( m_transfer_function->count() ) ) return OpacityMapControlPointsResult::InvalidIndex;

    // 点数は Control Points タブと同じ 2〜256。x と不透明度は 0〜1 に限る。
    if( points.size() < 2 || points.size() > 256 ) return OpacityMapControlPointsResult::InvalidPoints;
    QVector<QPair<float, float>> controlPoints;
    QVector<float> positions;
    for( const auto& point : points )
    {
        if( !std::isfinite( point.first ) || !std::isfinite( point.second ) ) return OpacityMapControlPointsResult::InvalidPoints;
        if( point.first < 0.0 || point.first > 1.0 || point.second < 0.0 || point.second > 1.0 ) return OpacityMapControlPointsResult::InvalidPoints;
        controlPoints.append( { static_cast<float>( point.first ), static_cast<float>( point.second ) } );
        positions.append( static_cast<float>( point.first ) );
    }
    // 同じ x の点は、並べ方で結果が変わるので受け付けない。Control Points タブは単精度で計算するため、単精度の値で比べる。
    std::sort( positions.begin(), positions.end() );
    if( std::adjacent_find( positions.begin(), positions.end() ) != positions.end() ) return OpacityMapControlPointsResult::InvalidPoints;

    // Opacity Map Editor の Control Points タブで点を入力した場合と同じく、編集中の設定に反映してから Apply する。
    const QVector<float> opacities = OpacityMapEditor::opacityMapFromControlPoints( controlPoints );
    m_transfer_function->at( static_cast<std::size_t>( index ) ).opacity.map = toStdVectorOpacities( opacities );
    updateUIFromUserInput( UpdateTarget::Opacity );
    onApply();

    // 送信済みの設定を読み戻し、対象の不透明度マップが制御点の折れ線と一致するか確認する。
    if( index >= static_cast<int>( m_last_sent_tf.count() ) ) return OpacityMapControlPointsResult::NotApplied;
    const auto& sentOpacityMap = m_last_sent_tf.at( static_cast<std::size_t>( index ) ).opacity.map;
    if( sentOpacityMap.empty() ) return OpacityMapControlPointsResult::NotApplied;
    const auto sentRange = std::minmax_element( sentOpacityMap.begin(), sentOpacityMap.end() );
    minOpacity = *sentRange.first;
    maxOpacity = *sentRange.second;

    // onApply() の差分判定と同じ許容差で比較する。
    bool same = sentOpacityMap.size() == static_cast<std::size_t>( opacities.size() );
    for( std::size_t i = 0; same && i < sentOpacityMap.size(); ++i )
    {
        const double sent = sentOpacityMap[i];
        const double expected = opacities.at( static_cast<qsizetype>( i ) );
        same = std::abs( sent - expected ) <= 1e-7;
    }
    return same ? OpacityMapControlPointsResult::Applied : OpacityMapControlPointsResult::NotApplied;
}

// 指定した伝達関数の色または不透明度について、値の範囲の決め方と最小・最大を設定して Apply し、送信済みの設定への反映結果を返す。
// userMin と userMax は mode が UserRange の場合だけ使う。反映結果とあわせて、範囲の状態を state に入れる。
TransferFunctionEditor::RangeResult TransferFunctionEditor::applyRange(
    const int index, const RangeTarget target, const TransferFunction::RangeMode mode, double userMin, double userMax, RangeState& state )
{
    Q_ASSERT( QThread::currentThread() == thread() );
    if( !m_web_sockets || !m_web_sockets->isConnected() ) return RangeResult::NotConnected;
    // 初回導通でサーバから伝達関数を受信するまでは、適用する対象がない。
    if( !m_transfer_function || !m_has_last_sent || !m_has_legend_transfer_function || m_transfer_function->count() == 0 )
        return RangeResult::Unavailable;
    if( !m_is_operator || !ui->applyPushButton->isEnabled() ) return RangeResult::Disabled;
    if( index < 0 || index >= static_cast<int>( m_transfer_function->count() ) ) return RangeResult::InvalidIndex;
    if( mode != TransferFunction::UserRange && mode != TransferFunction::ServerSide ) return RangeResult::InvalidRange;

    const bool isColor = target == RangeTarget::Color;
    if( mode == TransferFunction::UserRange )
    {
        // User Defined Min Max の入力欄と同じ上下限と小数の桁数で扱う。
        const QDoubleSpinBox* minSpinBox = isColor ? ui->colorUserDefinedMinDoubleSpinBox : ui->opacityUserDefinedMinDoubleSpinBox;
        const QDoubleSpinBox* maxSpinBox = isColor ? ui->colorUserDefinedMaxDoubleSpinBox : ui->opacityUserDefinedMaxDoubleSpinBox;
        if( !std::isfinite( userMin ) || !std::isfinite( userMax ) ) return RangeResult::InvalidRange;
        if( userMin < minSpinBox->minimum() || userMin > minSpinBox->maximum() ) return RangeResult::InvalidRange;
        if( userMax < maxSpinBox->minimum() || userMax > maxSpinBox->maximum() ) return RangeResult::InvalidRange;
        userMin = QString::number( userMin, 'f', minSpinBox->decimals() ).toDouble();
        userMax = QString::number( userMax, 'f', maxSpinBox->decimals() ).toDouble();
        // サーバは範囲を単精度で扱うため、単精度でも最小が最大より小さいことを確認する。
        if( !( static_cast<float>( userMin ) < static_cast<float>( userMax ) ) ) return RangeResult::InvalidRange;
    }

    // 入力欄やラジオボタンで操作した場合と同じく、編集中の設定に反映してから Apply する。
    const auto setRange = [&]( auto& function )
    {
        function.rangeMode = mode;
        if( mode == TransferFunction::UserRange ) function.userDefinedMinMax = { userMin, userMax };
    };
    if( isColor ) setRange( m_transfer_function->at( static_cast<std::size_t>( index ) ).color );
    else setRange( m_transfer_function->at( static_cast<std::size_t>( index ) ).opacity );
    updateUIFromUserInput( isColor ? UpdateTarget::Color : UpdateTarget::Opacity );
    onApply();

    // 送信済みの設定を読み戻し、範囲の決め方と値が指定の内容と一致するか確認する。
    if( index >= static_cast<int>( m_last_sent_tf.count() ) ) return RangeResult::NotApplied;
    const auto readState = [&]( const auto& sent, const auto& editing )
    {
        state.mode = sent.rangeMode;
        state.userMin = sent.userDefinedMinMax.first;
        state.userMax = sent.userDefinedMinMax.second;
        // Server Side Min Max の値は、データ要求のたびにサーバから編集中の設定へ届く。
        state.serverMin = editing.serverSideMinMax.first;
        state.serverMax = editing.serverSideMinMax.second;
    };
    const auto& sentItem = m_last_sent_tf.at( static_cast<std::size_t>( index ) );
    const auto& editingItem = m_transfer_function->at( static_cast<std::size_t>( index ) );
    if( isColor ) readState( sentItem.color, editingItem.color );
    else readState( sentItem.opacity, editingItem.opacity );

    // onApply() の差分判定と同じ許容差で比較する。
    const bool sameRange = mode != TransferFunction::UserRange ||
                           ( std::abs( state.userMin - userMin ) <= 1e-12 && std::abs( state.userMax - userMax ) <= 1e-12 );
    return state.mode == mode && sameRange ? RangeResult::Applied : RangeResult::NotApplied;
}

// 指定した伝達関数の色または不透明度の変数（色や不透明度を決める量の式）を設定して Apply し、送信済みの設定への反映結果を返す。
// 反映結果とあわせて、送信済みの設定の変数を sentVariable に入れる。
TransferFunctionEditor::VariableResult TransferFunctionEditor::applyVariable(
    const int index, const VariableTarget target, const QString& variable, QString& sentVariable )
{
    Q_ASSERT( QThread::currentThread() == thread() );
    if( !m_web_sockets || !m_web_sockets->isConnected() ) return VariableResult::NotConnected;
    // 初回導通でサーバから伝達関数を受信するまでは、適用する対象がない。
    if( !m_transfer_function || !m_has_last_sent || !m_has_legend_transfer_function || m_transfer_function->count() == 0 )
        return VariableResult::Unavailable;
    if( !m_is_operator || !ui->applyPushButton->isEnabled() ) return VariableResult::Disabled;
    if( index < 0 || index >= static_cast<int>( m_transfer_function->count() ) ) return VariableResult::InvalidIndex;
    // 成分数が分からないと、式に書かれた成分がデータにあるかを確かめられない。
    if( m_number_of_variables <= 0 ) return VariableResult::UnknownNumberOfVariables;
    // サーバは式を検査せずに読み取り、誤った式では異常終了することがある。送る前に、サーバが正しく読み取れる書き方かを確かめる。
    if( VariableEditor::checkExpression( variable, m_number_of_variables ) != VariableEditor::ExpressionError::NoError )
        return VariableResult::InvalidExpression;

    // Function の変数欄に式を入力した場合と同じく、編集中の設定に反映してから Apply する。
    const bool isColor = target == VariableTarget::Color;
    const std::string text = variable.toUtf8().constData();
    if( isColor ) m_transfer_function->at( static_cast<std::size_t>( index ) ).color.variable = text;
    else m_transfer_function->at( static_cast<std::size_t>( index ) ).opacity.variable = text;
    updateUIFromUserInput( isColor ? UpdateTarget::Color : UpdateTarget::Opacity );
    onApply();

    // 送信済みの設定を読み戻し、変数が指定した式と一致するか確認する。
    if( index >= static_cast<int>( m_last_sent_tf.count() ) ) return VariableResult::NotApplied;
    const auto& sentItem = m_last_sent_tf.at( static_cast<std::size_t>( index ) );
    const std::string& sent = isColor ? sentItem.color.variable : sentItem.opacity.variable;
    sentVariable = QString::fromUtf8( sent.c_str() );
    return sent == text ? VariableResult::Applied : VariableResult::NotApplied;
}

// MCPからApplyできる初期設定と操作権限があるか調べる。
bool TransferFunctionEditor::canApplyMcpSettings() const
{
    return m_has_last_sent && m_has_legend_transfer_function && m_is_operator && ui->applyPushButton->isEnabled();
}

namespace
{
// 合成式の関数参照を変数式の既存検証に渡し、サーバと同じ変換で参照範囲とトークン数を確認する。
bool validSynthesizer( QString expression, bool color, int count )
{
    expression.remove( QLatin1Char( ' ' ) );
    static const QRegularExpression scalar( QStringLiteral( R"(\b(?:q[0-9]+|dq[0-9]+[xyz]|[xyzXYZ])\b)" ) );
    static const QRegularExpression colorName( QStringLiteral( R"(\b[Cc]([1-9][0-9]*)\b)" ) );
    static const QRegularExpression opacityName( QStringLiteral( R"(\b[Oa]([1-9][0-9]*)\b)" ) );
    if( expression.contains( scalar ) ||
        VariableEditor::checkExpression( QString( expression ).replace( color ? colorName : opacityName, QStringLiteral( "q\\1" ) ),
                                         count ) != VariableEditor::ExpressionError::NoError )
        return false;

    FuncParser::ExpressionTokenizer tokenizer;
    tokenizer.tokenizeString( expression.replace( color ? QLatin1Char( 'C' ) : QLatin1Char( 'O' ),
                                                   color ? QLatin1Char( 'c' ) : QLatin1Char( 'a' ) ).toStdString() );
    FuncParser::ExpressionConverter tokens;
    tokens.convertExpToken( tokenizer.m_exp_token );
    if( tokens.token_array.empty() || tokens.token_array.size() > 128 || tokens.token_array.back() != END ) return false;
    int depth = 0;
    for( std::size_t i = 0; i + 1 < tokens.token_array.size(); ++i )
    {
        const int operation = tokens.token_array[i];
        if( operation == VARIABLE )
        {
            const int number = tokens.var_array[i] - ( color ? C1 : A1 ) + 1;
            if( number < 1 || number > count ) return false;
        }
        if( operation == VALUE || operation == VARIABLE ) ++depth;
        else if( ( operation >= PLUS && operation <= POW ) || ( operation >= SIGMOID && operation <= MAX ) )
        {
            if( depth < 2 ) return false;
            --depth;
        }
        else if( operation != COMMA && ( operation < MINUSF || operation > RECTFUNC || depth < 1 ) ) return false;
    }
    return depth == 1;
}

// RGB値をJSONの3要素の整数配列に変換する。
QVariantList rgbValues( const kvs::RGBColor& rgb )
{
    return { int( rgb.red() ), int( rgb.green() ), int( rgb.blue() ) };
}
}

// 削除対象への参照を調べてからGUIと同じ方法で伝達関数の総数を変更し、送信済みの数を返す。
TransferFunctionEditor::McpApplyResult TransferFunctionEditor::applyNumber( int number, int& sentNumber )
{
    if( number < numberOfTransferFunctions() &&
        ( !validSynthesizer( QString::fromStdString( m_transfer_function->colorSynthesizer() ), true, number ) ||
          !validSynthesizer( QString::fromStdString( m_transfer_function->opacitySynthesizer() ), false, number ) ) )
        return McpApplyResult::InvalidExpression;
    const auto previous = *m_transfer_function;
    const int colorIndex = ui->colorFunctionComboBox->currentIndex();
    const int opacityIndex = ui->opacityFunctionComboBox->currentIndex();
    ui->numberOfTransferFunctionSpinBox->setValue( number );
    if( !applyChanges() )
    {
        *m_transfer_function = previous;
        ui->numberOfTransferFunctionSpinBox->setValue( static_cast<int>( previous.count() ) );
        ui->colorFunctionComboBox->setCurrentIndex( colorIndex );
        ui->opacityFunctionComboBox->setCurrentIndex( opacityIndex );
        updateUIFromUserInput( UpdateTarget::Both );
        updateUIFromServer( UpdateTarget::Both );
        return McpApplyResult::SendFailed;
    }
    sentNumber = static_cast<int>( m_last_sent_tf.count() );
    return sentNumber == number ? McpApplyResult::Applied : McpApplyResult::NotApplied;
}

// 対象チャンネルに式を設定してApplyし、送信済みの合成式を返す。
TransferFunctionEditor::McpApplyResult TransferFunctionEditor::applySynthesizer(
    RangeTarget target, const QString& expression, QString& sentExpression )
{
    const bool color = target == RangeTarget::Color;
    if( !validSynthesizer( expression, color, numberOfTransferFunctions() ) ) return McpApplyResult::InvalidExpression;
    auto* editor = color ? ui->colorSynthesizerLineEdit : ui->opacitySynthesizerLineEdit;
    const auto previous = editor->text();
    editor->setText( expression );
    if( !applyChanges() )
    {
        editor->setText( previous );
        return McpApplyResult::SendFailed;
    }
    sentExpression = QString::fromStdString( color ? m_last_sent_tf.colorSynthesizer() : m_last_sent_tf.opacitySynthesizer() );
    return sentExpression == expression ? McpApplyResult::Applied : McpApplyResult::NotApplied;
}

// 検証済みのカラーマップをApplyし、送信済みの全RGB値が一致するか調べる。
TransferFunctionEditor::McpApplyResult TransferFunctionEditor::applyColorMap(
    int index, const QVector<QColor>& colors, QVector<QColor>& sentColors )
{
    auto& map = m_transfer_function->at( index ).color.map;
    auto previous = std::move( map );
    map = toStdVectorColors( colors );
    updateUIFromUserInput( UpdateTarget::Color );
    if( !applyChanges() )
    {
        map = std::move( previous );
        updateUIFromUserInput( UpdateTarget::Color );
        return McpApplyResult::SendFailed;
    }
    if( static_cast<std::size_t>( index ) >= m_last_sent_tf.count() ) return McpApplyResult::NotApplied;
    sentColors = toQVectorColors( m_last_sent_tf.at( index ).color.map );
    return sentColors == colors ? McpApplyResult::Applied : McpApplyResult::NotApplied;
}

// 送信済みの設定を更新し、変数または有効な集計範囲が変わった関数の統計を無効にする。
void TransferFunctionEditor::updateSentSettings( const TransferFunction& settings )
{
    bool changed = !m_has_last_sent || settings.count() != m_last_sent_tf.count() ||
        settings.colorSynthesizer() != m_last_sent_tf.colorSynthesizer() ||
        settings.opacitySynthesizer() != m_last_sent_tf.opacitySynthesizer();
    m_statistics_revisions.resize( settings.count() );
    for( std::size_t i = 0; i < settings.count(); ++i )
    {
        const auto updateRevision = [&]( const auto& channel, const auto* previous, StatisticsRevision& revision )
        {
            if( !previous || channel.variable != previous->variable )
                revision.variable = revision.histogram = ++m_statistics_revision;
            else if( channel.rangeMode != previous->rangeMode ||
                     ( channel.rangeMode == TransferFunction::UserRange && channel.userDefinedMinMax != previous->userDefinedMinMax ) )
                revision.histogram = ++m_statistics_revision;
        };
        const auto* previous = m_has_last_sent && i < m_last_sent_tf.count() ? &m_last_sent_tf.at( i ) : nullptr;
        updateRevision( settings.at( i ).color, previous ? &previous->color : nullptr, m_statistics_revisions[i][0] );
        updateRevision( settings.at( i ).opacity, previous ? &previous->opacity : nullptr, m_statistics_revisions[i][1] );
        if( !changed )
        {
            const auto sameSettings = []( const auto& channel, const auto& prior )
            {
                return channel.variable == prior.variable && channel.rangeMode == prior.rangeMode &&
                       channel.userDefinedMinMax == prior.userDefinedMinMax && channel.map == prior.map;
            };
            changed = !sameSettings( settings.at( i ).color, previous->color ) ||
                      !sameSettings( settings.at( i ).opacity, previous->opacity );
        }
    }
    if( changed ) ++m_sent_revision;
    m_last_sent_tf = settings;
    m_has_last_sent = true;
}

// 送信済みの設定と、ボリューム、ステップ、集計条件が一致する受信統計をJSON向けの値にする。
QVariant TransferFunctionEditor::sentSettings( bool includeMaps, bool includeHistograms, const QString& uuid, int timeStep ) const
{
    using namespace Protocol::Key;
    const auto key = []( std::string_view name ) { return QString::fromUtf8( name ); };
    if( !m_has_last_sent ) return {};
    const auto& statistics = m_particle_histograms;
    const bool matchingVolume = !uuid.isEmpty() && statistics.uuid == uuid;
    const bool matchingStep = matchingVolume && statistics.timeStep == timeStep;
    QVariantList functions;
    for( std::size_t i = 0; i < m_last_sent_tf.count(); ++i )
    {
        const auto entry = matchingStep && i < static_cast<std::size_t>( statistics.data.size() )
                         ? statistics.data.at( static_cast<qsizetype>( i ) ).toObject() : QJsonObject{};
        const auto serialize = [&]( const auto& channel, bool color, const QString& name )
        {
            const auto channelIndex = color ? 0 : 1;
            const auto& revision = m_statistics_revisions[i][channelIndex];
            const auto* received = matchingStep && i < statistics.revisions.size()
                                 ? &statistics.revisions[i][channelIndex] : nullptr;
            const bool validRange = received && received->variable == revision.variable;
            const bool serverRange = channel.rangeMode == TransferFunction::ServerSide;
            const auto min = entry.value( key( color ? ColorServerRangeMin : OpacityServerRangeMin ) );
            const auto max = entry.value( key( color ? ColorServerRangeMax : OpacityServerRangeMax ) );
            const bool validMinMax = validRange && min.isDouble() && max.isDouble() &&
                                     std::isfinite( min.toDouble() ) && std::isfinite( max.toDouble() ) &&
                                     min.toDouble() <= max.toDouble();
            QVariantMap range{
                { key( McpMode ), serverRange ? QStringLiteral( "server" ) : QStringLiteral( "user" ) },
                { key( McpTransferFunctionUserMin ), channel.userDefinedMinMax.first },
                { key( McpTransferFunctionUserMax ), channel.userDefinedMinMax.second },
                { key( McpTransferFunctionServerMin ), validMinMax ? min.toVariant() : QVariant{} },
                { key( McpTransferFunctionServerMax ), validMinMax ? max.toVariant() : QVariant{} }
            };
            QVariantMap result{
                { key( McpTransferFunctionName ), name },
                { key( McpTransferFunctionVariable ), QString::fromStdString( channel.variable ) },
                { key( McpTransferFunctionRange ), range }
            };
            if( includeHistograms )
            {
                const auto mode = entry.value( key( color ? ColorRangeMode : OpacityRangeMode ) ).toInt();
                const auto bins = entry.value( key( color ? ColorHistogram : OpacityHistogram ) ).toArray();
                const auto sameBound = [&]( std::string_view name, double bound )
                {
                    const auto value = entry.value( key( name ) );
                    return value.isDouble() && static_cast<float>( value.toDouble() ) == static_cast<float>( bound );
                };
                const bool validBins = validRange && received->histogram == revision.histogram &&
                    mode == channel.rangeMode && ( serverRange ? validMinMax :
                        sameBound( color ? ColorUserRangeMin : OpacityUserRangeMin, channel.userDefinedMinMax.first ) &&
                        sameBound( color ? ColorUserRangeMax : OpacityUserRangeMax, channel.userDefinedMinMax.second ) ) &&
                    !bins.isEmpty() && std::all_of( bins.begin(), bins.end(), []( const QJsonValue& value )
                    {
                        return value.isDouble() && value.toInteger( -1 ) >= 0;
                    } );
                result.insert( key( McpTransferFunctionHistogram ), validBins ? QVariant( bins.toVariantList() ) : QVariant{} );
            }
            return result;
        };
        const auto& item = m_last_sent_tf.at( i );
        auto color = serialize( item.color, true, QStringLiteral( "C%1" ).arg( static_cast<int>( i + 1 ) ) );
        auto opacity = serialize( item.opacity, false, QStringLiteral( "O%1" ).arg( static_cast<int>( i + 1 ) ) );
        if( includeMaps )
        {
            QVariantList colorMap;
            QVariantList opacityMap;
            for( const auto& rgb : item.color.map ) colorMap.append( QVariant( rgbValues( rgb ) ) );
            for( float value : item.opacity.map ) opacityMap.append( value );
            color.insert( key( McpTransferFunctionMap ), colorMap );
            opacity.insert( key( McpTransferFunctionMap ), opacityMap );
        }
        functions.append( QVariantMap{
            { key( McpTransferFunctionIndex ), static_cast<int>( i ) },
            { key( McpTransferFunctionColor ), color },
            { key( McpTransferFunctionOpacity ), opacity }
        } );
    }
    QVariant statisticsSource;
    if( matchingVolume && !statistics.data.isEmpty() && statistics.sentRevision != 0 )
    {
        statisticsSource = QVariantMap{
            { key( McpDataRequestId ), statistics.serial ? QVariant::fromValue( statistics.serial ) : QVariant{} },
            { key( McpSentRevision ), QVariant::fromValue( statistics.sentRevision ) },
            { key( TimeStep ), statistics.timeStep },
            { key( McpVolumeUuid ), statistics.uuid }
        };
    }
    return QVariantMap{
        { key( McpSentRevision ), QVariant::fromValue( sentRevision() ) },
        { key( McpStatisticsSource ), statisticsSource },
        { key( McpTransferFunctionCount ), static_cast<int>( m_last_sent_tf.count() ) },
        { key( McpColorFunctionSynthesizer ), QString::fromStdString( m_last_sent_tf.colorSynthesizer() ) },
        { key( McpOpacityFunctionSynthesizer ), QString::fromStdString( m_last_sent_tf.opacitySynthesizer() ) },
        { key( McpTransferFunctions ), functions }
    };
}

// サーバから届いたデータの成分数（変数の式に書ける q1〜qN の N）を保持する。
void TransferFunctionEditor::onUpdateNumberOfVector( const int numberOfVector )
{
    m_number_of_variables = numberOfVector;
}

// データの成分数を返す。まだ届いていない場合は 0 以下を返す。
int TransferFunctionEditor::numberOfVariables() const
{
    return m_number_of_variables;
}

void TransferFunctionEditor::onOperatorStateUpdate( const bool operatorState )
{
    m_is_operator = operatorState;

    ui->numberOfTransferFunctionSpinBox->setEnabled( m_is_operator );

    ui->colorSynthesizerLineEdit             ->setEnabled( m_is_operator );
    ui->colorFunctionVariableLineEdit        ->setEnabled( m_is_operator );
    ui->colorFunctionVariableEditorPushButton->setEnabled( m_is_operator );
    ui->colorUserDefinedMinMaxRadioButton    ->setEnabled( m_is_operator );
    ui->colorServerSideMinMaxRadioButton     ->setEnabled( m_is_operator );
    ui->colorUserDefinedMinDoubleSpinBox     ->setEnabled( m_is_operator );
    ui->colorUserDefinedMaxDoubleSpinBox     ->setEnabled( m_is_operator );
    ui->colorMapEditPushButton               ->setEnabled( m_is_operator );

    ui->opacitySynthesizerLineEdit             ->setEnabled( m_is_operator );
    ui->opacityFunctionVariableLineEdit        ->setEnabled( m_is_operator );
    ui->opacityFunctionVariableEditorPushButton->setEnabled( m_is_operator );
    ui->opacityUserDefinedMinMaxRadioButton    ->setEnabled( m_is_operator );
    ui->opacityServerSideMinMaxRadioButton     ->setEnabled( m_is_operator );
    ui->opacityUserDefinedMinDoubleSpinBox     ->setEnabled( m_is_operator );
    ui->opacityUserDefinedMaxDoubleSpinBox     ->setEnabled( m_is_operator );
    ui->opacityMapEditPushButton               ->setEnabled( m_is_operator );

    ui->exportPushButton                       ->setEnabled( m_is_operator );
    ui->importPushButton                       ->setEnabled( m_is_operator );
    ui->applyPushButton                        ->setEnabled( m_is_operator );
}

void TransferFunctionEditor::onReceiveTransferFunctionParameter( const QJsonObject& payload )
{
    // NOTE:初回導通時に送られてくる初期伝達関数
    if( !m_transfer_function ) { return; }

    const auto kTFNumber              = QString::fromUtf8( Protocol::Key::TFNumber );
    const auto kColorSynthesizer      = QString::fromUtf8( Protocol::Key::ColorSynthesizer );
    const auto kOpacitySynthesizer    = QString::fromUtf8( Protocol::Key::OpacitySynthesizer );
    const auto kData                  = QString::fromUtf8( Protocol::Key::Data );
    const auto kIndex                 = QString::fromUtf8( Protocol::Key::Index );

    const auto kColorVariable         = QString::fromUtf8( Protocol::Key::ColorVariable );
    const auto kColorRangeMode        = QString::fromUtf8( Protocol::Key::ColorRangeMode );
    const auto kColorUserRangeMin     = QString::fromUtf8( Protocol::Key::ColorUserRangeMin );
    const auto kColorUserRangeMax     = QString::fromUtf8( Protocol::Key::ColorUserRangeMax );
    const auto kColorServerRangeMin   = QString::fromUtf8( Protocol::Key::ColorServerRangeMin );
    const auto kColorServerRangeMax   = QString::fromUtf8( Protocol::Key::ColorServerRangeMax );
    const auto kColorMap              = QString::fromUtf8( Protocol::Key::ColorMap );
    const auto kColorHistogram        = QString::fromUtf8( Protocol::Key::ColorHistogram );

    const auto kOpacityVariable       = QString::fromUtf8( Protocol::Key::OpacityVariable );
    const auto kOpacityRangeMode      = QString::fromUtf8( Protocol::Key::OpacityRangeMode );
    const auto kOpacityUserRangeMin   = QString::fromUtf8( Protocol::Key::OpacityUserRangeMin );
    const auto kOpacityUserRangeMax   = QString::fromUtf8( Protocol::Key::OpacityUserRangeMax );
    const auto kOpacityServerRangeMin = QString::fromUtf8( Protocol::Key::OpacityServerRangeMin );
    const auto kOpacityServerRangeMax = QString::fromUtf8( Protocol::Key::OpacityServerRangeMax );
    const auto kOpacityMap            = QString::fromUtf8( Protocol::Key::OpacityMap );
    const auto kOpacityHistogram      = QString::fromUtf8( Protocol::Key::OpacityHistogram );

    if( payload.contains( kTFNumber ) )
    {
        ui->numberOfTransferFunctionSpinBox->setValue( payload.value( kTFNumber ).toInt() );
    }

    // Synthesizer
    if( payload.contains( kColorSynthesizer ) )
    {
        m_transfer_function->setColorSynthesizer( payload.value( kColorSynthesizer ).toString().toUtf8().constData() );
        ui->colorSynthesizerLineEdit->setText( QString::fromUtf8( m_transfer_function->colorSynthesizer() ) );
    }

    if( payload.contains( kOpacitySynthesizer ) )
    {
        m_transfer_function->setOpacitySynthesizer( payload.value( kOpacitySynthesizer ).toString().toUtf8().constData() );
        ui->opacitySynthesizerLineEdit->setText( QString::fromUtf8( m_transfer_function->opacitySynthesizer() ) );
    }

    if( !payload.contains( kData ) || !payload.value( kData ).isArray() ) return;
    const QJsonArray tfArray = payload.value( kData ).toArray();

    TransferFunction received = m_has_last_sent ? m_last_sent_tf : TransferFunction{};
    if( payload.contains( kTFNumber ) )
    {
        const auto count = static_cast<std::size_t>( ui->numberOfTransferFunctionSpinBox->value() );
        while( received.count() > count ) received.removeTransferFunction( received.count() - 1 );
        while( received.count() < count ) received.addTransferFunction( {} );
    }
    if( payload.contains( kColorSynthesizer ) ) received.setColorSynthesizer( payload.value( kColorSynthesizer ).toString().toStdString() );
    if( payload.contains( kOpacitySynthesizer ) ) received.setOpacitySynthesizer( payload.value( kOpacitySynthesizer ).toString().toStdString() );

    auto applyPatchToIndex = [&]( TransferFunction& settings, int idx, const QJsonObject& tf )
    {
        if( idx < 0 || static_cast<std::size_t>( idx ) >= settings.count() ) { return; }

        // Color
        if( tf.contains( kColorVariable ) )
        {
            settings.at( idx ).color.variable = tf.value( kColorVariable ).toString().toUtf8().constData();
        }
        if( tf.contains( kColorRangeMode ) )
        {
            settings.at( idx ).color.rangeMode =
                static_cast<TransferFunction::RangeMode>( tf.value( kColorRangeMode ).toInt() );
        }
        if( tf.contains( kColorUserRangeMin ) )
        {
            settings.at( idx ).color.userDefinedMinMax.first = tf.value( kColorUserRangeMin ).toDouble();
        }
        if( tf.contains( kColorUserRangeMax ) )
        {
            settings.at( idx ).color.userDefinedMinMax.second = tf.value( kColorUserRangeMax ).toDouble();
        }
        if( tf.contains( kColorServerRangeMin ) )
        {
            settings.at( idx ).color.serverSideMinMax.first = tf.value( kColorServerRangeMin ).toDouble();
        }
        if( tf.contains( kColorServerRangeMax ) )
        {
            settings.at( idx ).color.serverSideMinMax.second = tf.value( kColorServerRangeMax ).toDouble();
        }
        if( tf.contains( kColorMap ) && tf.value( kColorMap ).isArray() )
        {
            const QJsonArray colorArr = tf.value( kColorMap ).toArray();

            std::vector<kvs::RGBColor> colorMapTemp;
            colorMapTemp.reserve( colorArr.size() );

            for( const QJsonValue& rgbVal : colorArr )
            {
                if( !rgbVal.isArray() ) continue;
                const QJsonArray rgb = rgbVal.toArray();
                if( rgb.size() == 3 )
                {
                    kvs::RGBColor color(
                        static_cast<unsigned char>( rgb[0].toInt() ),
                        static_cast<unsigned char>( rgb[1].toInt() ),
                        static_cast<unsigned char>( rgb[2].toInt() ) );
                    colorMapTemp.push_back( color );
                }
            }

            settings.at( idx ).color.map = std::move( colorMapTemp );
        }
        if( tf.contains( kColorHistogram ) && tf.value( kColorHistogram ).isArray() )
        {
            const QJsonArray colorHistArr = tf.value( kColorHistogram ).toArray();

            std::vector<int> colorHistogramTemp;
            colorHistogramTemp.reserve( colorHistArr.size() );

            for( const QJsonValue& hv : colorHistArr )
            {
                colorHistogramTemp.push_back( hv.toInt() );
            }

            settings.at( idx ).color.histogram = std::move( colorHistogramTemp );
        }

        // Opacity
        if( tf.contains( kOpacityVariable ) )
        {
            settings.at( idx ).opacity.variable = tf.value( kOpacityVariable ).toString().toUtf8().constData();
        }
        if( tf.contains( kOpacityRangeMode ) )
        {
            settings.at( idx ).opacity.rangeMode =
                static_cast<TransferFunction::RangeMode>( tf.value( kOpacityRangeMode ).toInt() );
        }
        if( tf.contains( kOpacityUserRangeMin ) )
        {
            settings.at( idx ).opacity.userDefinedMinMax.first = tf.value( kOpacityUserRangeMin ).toDouble();
        }
        if( tf.contains( kOpacityUserRangeMax ) )
        {
            settings.at( idx ).opacity.userDefinedMinMax.second = tf.value( kOpacityUserRangeMax ).toDouble();
        }
        if( tf.contains( kOpacityServerRangeMin ) )
        {
            settings.at( idx ).opacity.serverSideMinMax.first = tf.value( kOpacityServerRangeMin ).toDouble();
        }
        if( tf.contains( kOpacityServerRangeMax ) )
        {
            settings.at( idx ).opacity.serverSideMinMax.second = tf.value( kOpacityServerRangeMax ).toDouble();
        }
        if( tf.contains( kOpacityMap ) && tf.value( kOpacityMap ).isArray() )
        {
            const QJsonArray opacityArr = tf.value( kOpacityMap ).toArray();

            std::vector<float> opacityMapTemp;
            opacityMapTemp.reserve( opacityArr.size() );

            for( const QJsonValue& ov : opacityArr )
            {
                opacityMapTemp.push_back( static_cast<float>( ov.toDouble() ) );
            }

            settings.at( idx ).opacity.map = std::move( opacityMapTemp );
        }
        if( tf.contains( kOpacityHistogram ) && tf.value( kOpacityHistogram ).isArray() )
        {
            const QJsonArray opacityHistArr = tf.value( kOpacityHistogram ).toArray();

            std::vector<int> opacityHistogramTemp;
            opacityHistogramTemp.reserve( opacityHistArr.size() );

            for( const QJsonValue& hv : opacityHistArr )
            {
                opacityHistogramTemp.push_back( hv.toInt() );
            }

            settings.at( idx ).opacity.histogram = std::move( opacityHistogramTemp );
        }
    };

    for( int i = 0; i < tfArray.size(); ++i )
    {
        const QJsonValue v = tfArray.at( i );
        if( !v.isObject() ) continue;

        const QJsonObject tf = v.toObject();

        int idx = i;
        if( tf.contains( kIndex ) )
        {
            idx = tf.value( kIndex ).toInt();
        }

        applyPatchToIndex( *m_transfer_function, idx, tf );
        applyPatchToIndex( received, idx, tf );
    }

    updateSentSettings( received );
    m_legend_transfer_function = *m_transfer_function;
    m_has_legend_transfer_function = true;

    // NOTE:初回導通なので両UIを更新
    updateUIFromUserInput( UpdateTarget::Both );
    updateUIFromServer( UpdateTarget::Both );
    emitLegendTransferFunctionUpdate();
}

void TransferFunctionEditor::onReceiveRequestDataAtTransferFunctionParameter( const QJsonObject& payload )
{    
    // NOTE:時系列更新時に遅れてくる伝達関数
    // UserRangeMode,UserRangeMin,UserRangeMaxはUIに反映しないColorMapSelectorで使用する
    if( !m_transfer_function ) return;

    const auto kData                  = QString::fromUtf8( Protocol::Key::Data );

    const auto kColorRangeMode        = QString::fromUtf8( Protocol::Key::ColorRangeMode );
    const auto kColorUserRangeMin     = QString::fromUtf8( Protocol::Key::ColorUserRangeMin );
    const auto kColorUserRangeMax     = QString::fromUtf8( Protocol::Key::ColorUserRangeMax );
    const auto kColorServerRangeMin   = QString::fromUtf8( Protocol::Key::ColorServerRangeMin );
    const auto kColorServerRangeMax   = QString::fromUtf8( Protocol::Key::ColorServerRangeMax );
    const auto kColorMap              = QString::fromUtf8( Protocol::Key::ColorMap );
    const auto kColorHistogram        = QString::fromUtf8( Protocol::Key::ColorHistogram );

    const auto kOpacityRangeMode      = QString::fromUtf8( Protocol::Key::OpacityRangeMode );
    const auto kOpacityUserRangeMin   = QString::fromUtf8( Protocol::Key::OpacityUserRangeMin );
    const auto kOpacityUserRangeMax   = QString::fromUtf8( Protocol::Key::OpacityUserRangeMax );
    const auto kOpacityServerRangeMin = QString::fromUtf8( Protocol::Key::OpacityServerRangeMin );
    const auto kOpacityServerRangeMax = QString::fromUtf8( Protocol::Key::OpacityServerRangeMax );
    const auto kOpacityHistogram      = QString::fromUtf8( Protocol::Key::OpacityHistogram );

    if( !payload.contains( kData ) || !payload.value( kData ).isArray() ) return;
    const QJsonArray tfArray = payload.value( kData ).toArray();
    const int tfNumber       = tfArray.size();

    const int colorIndex = ui->colorFunctionComboBox->currentIndex();
    if( colorIndex < 0 || colorIndex >= tfNumber ) return;

    TransferFunction legendBar;
    // LegendBar用
    for( int i = 0; i < tfNumber; ++i )
    {
        const QJsonValue v = tfArray.at( i );
        if( !v.isObject() ) continue;

        const QJsonObject tf = v.toObject();

        TransferFunction::Item item;

        // Color
        if( tf.contains( kColorRangeMode ) )
        {
            item.color.rangeMode = static_cast<TransferFunction::RangeMode>( tf.value( kColorRangeMode ).toInt() );
        }

        if( tf.contains( kColorUserRangeMin ) )
        {
            item.color.userDefinedMinMax.first = tf.value( kColorUserRangeMin ).toDouble();
        }

        if( tf.contains( kColorUserRangeMax ) )
        {
            item.color.userDefinedMinMax.second = tf.value( kColorUserRangeMax ).toDouble();
        }

        if( tf.contains( kColorServerRangeMin ) )
        {
            item.color.serverSideMinMax.first = tf.value( kColorServerRangeMin ).toDouble();
        }

        if( tf.contains( kColorServerRangeMax ) )
        {
            item.color.serverSideMinMax.second = tf.value( kColorServerRangeMax ).toDouble();
        }

        if( tf.contains( kColorMap ) && tf.value( kColorMap ).isArray() )
        {
            const QJsonArray colorArr = tf.value( kColorMap ).toArray();

            std::vector<kvs::RGBColor> colorMapTemp;
            colorMapTemp.reserve( colorArr.size() );

            for( const QJsonValue& rgbVal : colorArr )
            {
                if( !rgbVal.isArray() ) continue;
                const QJsonArray rgb = rgbVal.toArray();
                if( rgb.size() == 3 )
                {
                    kvs::RGBColor color(
                        static_cast<unsigned char>( rgb[0].toInt() ),
                        static_cast<unsigned char>( rgb[1].toInt() ),
                        static_cast<unsigned char>( rgb[2].toInt() ) );
                    colorMapTemp.push_back( color );
                }
            }

            item.color.map = std::move( colorMapTemp );
        }

        legendBar.addTransferFunction( item );
    }

    // NOTE:コンボボックスのアイテム分だけループする、それ以外は無視
    for( int i = 0; i < ui->colorFunctionComboBox->count(); ++i )
    {
        const QJsonValue v = tfArray.at( i );
        if( !v.isObject() ) continue;

        const QJsonObject tf = v.toObject();

        // Color
        // if( tf.contains( kColorRangeMode ) )
        // {
        //     m_transfer_function->at( i ).color.rangeMode = static_cast<TransferFunction::RangeMode>( tf.value( kColorRangeMode ).toInt() );
        // }

        // if( tf.contains( kColorUserRangeMin ) )
        // {
        //     m_transfer_function->at( i ).color.userDefinedMinMax.first = tf.value( kColorUserRangeMin ).toDouble();
        // }
        // if( tf.contains( kColorUserRangeMax ) )
        // {
        //     m_transfer_function->at( i ).color.userDefinedMinMax.second = tf.value( kColorUserRangeMax ).toDouble();
        // }
        if( tf.contains( kColorServerRangeMin ) )
        {
            m_transfer_function->at( i ).color.serverSideMinMax.first = tf.value( kColorServerRangeMin ).toDouble();
        }
        if( tf.contains( kColorServerRangeMax ) )
        {
            m_transfer_function->at( i ).color.serverSideMinMax.second = tf.value( kColorServerRangeMax ).toDouble();
        }
        if( tf.contains( kColorHistogram ) && tf.value( kColorHistogram ).isArray() )
        {
            const QJsonArray colorHistArr = tf.value( kColorHistogram ).toArray();

            std::vector<int> colorHistogramTemp;
            colorHistogramTemp.reserve( colorHistArr.size() );

            for( const QJsonValue& hv : colorHistArr )
            {
                colorHistogramTemp.push_back( hv.toInt() );
            }

            m_transfer_function->at( i ).color.histogram = std::move( colorHistogramTemp );
        }
        // Opacity
        // if( tf.contains( kOpacityRangeMode ) )
        // {
        //     m_transfer_function->at( i ).opacity.rangeMode = static_cast<TransferFunction::RangeMode>( tf.value( kOpacityRangeMode ).toInt() );
        // }

        // if( tf.contains( kOpacityUserRangeMin ) )
        // {
        //     m_transfer_function->at( i ).opacity.userDefinedMinMax.first = tf.value( kOpacityUserRangeMin ).toDouble();
        // }
        // if( tf.contains( kOpacityUserRangeMax ) )
        // {
        //     m_transfer_function->at( i ).opacity.userDefinedMinMax.second = tf.value( kOpacityUserRangeMax ).toDouble();
        // }
        if( tf.contains( kOpacityServerRangeMin ) )
        {
            m_transfer_function->at( i ).opacity.serverSideMinMax.first = tf.value( kOpacityServerRangeMin ).toDouble();
        }
        if( tf.contains( kOpacityServerRangeMax ) )
        {
            m_transfer_function->at( i ).opacity.serverSideMinMax.second = tf.value( kOpacityServerRangeMax ).toDouble();
        }
        if( tf.contains( kOpacityHistogram ) && tf.value( kOpacityHistogram ).isArray() )
        {
            const QJsonArray OpacityHistArr = tf.value( kOpacityHistogram ).toArray();

            std::vector<int> OpacityHistogramTemp;
            OpacityHistogramTemp.reserve( OpacityHistArr.size() );

            for( const QJsonValue& hv : OpacityHistArr )
            {
                OpacityHistogramTemp.push_back( hv.toInt() );
            }

            m_transfer_function->at( i ).opacity.histogram = std::move( OpacityHistogramTemp );
        }
    }
    updateUIFromServer( UpdateTarget::Both );
    m_legend_transfer_function = legendBar;
    m_has_legend_transfer_function = true;
    emitLegendTransferFunctionUpdate();
}

void TransferFunctionEditor::onLoadParameter( const QString& filePath )
{
    qDebug() << __FILE__ << ":" << __func__ << ":" << filePath;
}

void TransferFunctionEditor::onSaveParameter( const QString& filePath )
{
    qDebug() << __FILE__ << ":" << __func__ << ":" << filePath;
}

void TransferFunctionEditor::updateUIFromUserInput( UpdateTarget target )
{
    // NOTE:ユーザの操作によってのみ更新されるUI
    if( !m_transfer_function ) return;

    const int tfCount = static_cast<int>( m_transfer_function->count() );

    if( target == UpdateTarget::Color || target == UpdateTarget::Both )
    { // Color
        if( ui->colorFunctionComboBox->count() < tfCount ) return;
        const int colorIndex = ui->colorFunctionComboBox->currentIndex();
        if( colorIndex < 0 || colorIndex >= tfCount )
        {
            // コンボ操作でシグナルが飛んで再入しないようにする
            const QSignalBlocker blocker( ui->colorFunctionComboBox );

            ui->colorFunctionVariableLineEdit->clear();

            ui->colorUserDefinedMinDoubleSpinBox->setValue( 0.0 );
            ui->colorUserDefinedMaxDoubleSpinBox->setValue( 0.0 );
            ui->colorServerSideMinDoubleSpinBox->setValue( 0.0 );
            ui->colorServerSideMaxDoubleSpinBox->setValue( 0.0 );

            ui->colorMap->setColors(
                toQVectorColors(
                    std::vector<kvs::RGBColor>( 256, kvs::RGBColor( 0, 0, 0 ) )
                    )
                );

            ui->colorHistogram->setDatas( {} );
            return;
        }

        const auto& c = m_transfer_function->at( static_cast<size_t>( colorIndex ) ).color;

        ui->colorFunctionVariableLineEdit    ->setText( QString::fromStdString( c.variable ) );
        ui->colorUserDefinedMinMaxRadioButton->setChecked( c.rangeMode == TransferFunction::UserRange );
        ui->colorServerSideMinMaxRadioButton ->setChecked( c.rangeMode == TransferFunction::ServerSide );
        ui->colorUserDefinedMinDoubleSpinBox ->setValue( c.userDefinedMinMax.first );
        ui->colorUserDefinedMaxDoubleSpinBox ->setValue( c.userDefinedMinMax.second );
        ui->colorMap                         ->setColors( toQVectorColors( c.map ) );
    }
    if( target == UpdateTarget::Opacity || target == UpdateTarget::Both )
    { // Opacity
        if( ui->opacityFunctionComboBox->count() < tfCount ) return;
        const int OpacityIndex = ui->opacityFunctionComboBox->currentIndex();
        if( OpacityIndex < 0 || OpacityIndex >= tfCount )
        {
            // コンボ操作でシグナルが飛んで再入しないようにする
            const QSignalBlocker blocker( ui->opacityFunctionComboBox );

            ui->opacityFunctionVariableLineEdit->clear();

            ui->opacityUserDefinedMinDoubleSpinBox->setValue( 0.0 );
            ui->opacityUserDefinedMaxDoubleSpinBox->setValue( 0.0 );
            ui->opacityServerSideMinDoubleSpinBox->setValue( 0.0 );
            ui->opacityServerSideMaxDoubleSpinBox->setValue( 0.0 );

            ui->opacityMap->setOpacities( toQVectorOpacities( std::vector<float>( 256, 0 ) ) );

            ui->opacityHistogram->setDatas( {} );
            return;
        }

        const auto& o = m_transfer_function->at( static_cast<size_t>( OpacityIndex ) ).opacity;

        ui->opacityFunctionVariableLineEdit    ->setText( QString::fromStdString( o.variable ) );
        ui->opacityUserDefinedMinMaxRadioButton->setChecked( o.rangeMode == TransferFunction::UserRange );
        ui->opacityServerSideMinMaxRadioButton ->setChecked( o.rangeMode == TransferFunction::ServerSide );
        ui->opacityUserDefinedMinDoubleSpinBox ->setValue( o.userDefinedMinMax.first );
        ui->opacityUserDefinedMaxDoubleSpinBox ->setValue( o.userDefinedMinMax.second );
        ui->opacityMap                         ->setOpacities( toQVectorOpacities( o.map ) );
    }
}

void TransferFunctionEditor::updateUIFromServer( UpdateTarget target )
{
    // NOTE:時系列更新時によってのみ更新されるUI
    if( !m_transfer_function ) return;

    const int tfCount = static_cast<int>( m_transfer_function->count() );

     // Color
    if( target == UpdateTarget::Color || target == UpdateTarget::Both )
    {
        if( ui->colorFunctionComboBox->count() < tfCount ) return;
        const int colorIndex = ui->colorFunctionComboBox->currentIndex();
        if( colorIndex < 0 || colorIndex >= tfCount ) return;

        const auto& c = m_transfer_function->at( static_cast<size_t>( colorIndex ) ).color;

        ui->colorServerSideMinDoubleSpinBox->setValue( c.serverSideMinMax.first );
        ui->colorServerSideMaxDoubleSpinBox->setValue( c.serverSideMinMax.second );
        ui->colorHistogram                 ->setDatas( c.histogram );
    }
     // Opacity
    if( target == UpdateTarget::Opacity || target == UpdateTarget::Both )
    {
        if( ui->opacityFunctionComboBox->count() < tfCount ) return;
        const int opacityIndex = ui->opacityFunctionComboBox->currentIndex();
        if( opacityIndex < 0 || opacityIndex >= tfCount ) return;

        const auto& c = m_transfer_function->at( static_cast<size_t>( opacityIndex ) ).opacity;

        ui->opacityServerSideMinDoubleSpinBox->setValue( c.serverSideMinMax.first );
        ui->opacityServerSideMaxDoubleSpinBox->setValue( c.serverSideMinMax.second );
        ui->opacityHistogram                 ->setDatas( c.histogram );
    }
}

void TransferFunctionEditor::onNumberOfTransferFunctionValueChanged( const int numberOfTransferFunction )
{
    if( !m_transfer_function ) return;

    constexpr int bins = 256;

    const int current = static_cast<int>( m_transfer_function->count() );
    const int target  = numberOfTransferFunction;

    auto makeDefaultItem = []() -> TransferFunction::Item
    {
        TransferFunction::Item item;
        item.color.variable            = "q1";
        item.color.rangeMode           = TransferFunction::UserRange;
        item.color.userDefinedMinMax   = { 0.0, 1.0 };
        item.color.serverSideMinMax    = { 0.0, 1.0 };
        item.color.map                 = toStdVectorColors( defaultColor() );
        item.color.histogram           = std::vector<int>( bins, 0 );

        item.opacity.variable          = "q1";
        item.opacity.rangeMode         = TransferFunction::UserRange;
        item.opacity.userDefinedMinMax = { 0.0, 1.0 };
        item.opacity.serverSideMinMax  = { 0.0, 1.0 };
        item.opacity.histogram         = std::vector<int>( bins, 0 );

        item.opacity.map.resize( bins );
        for( int i = 0; i < bins; ++i )
        {
            item.opacity.map[i] = static_cast<float>( i ) / static_cast<float>( bins - 1 );
        }

        return item;
    };

    if( target > current )
    {
        const int add = target - current;
        for( int i = 0; i < add; ++i )
        {
            m_transfer_function->addTransferFunction( makeDefaultItem() );
        }
    }
    else if( target < current )
    {
        const int remove = current - target;
        for( int i = 0; i < remove; ++i )
        {
            m_transfer_function->removeTransferFunction( m_transfer_function->count() - 1 );
        }
    }

    // NOTE:コンボボックスのアップデート
    const int tfCount = static_cast<int>( m_transfer_function->count() );

    auto syncCombo = [tfCount]( QComboBox* combo, const QString& prefix )
    {
        int index          = combo->currentIndex();
        const int maxIndex = tfCount - 1;

        if( tfCount <= 0 )
        {
            combo->clear();
            combo->setCurrentIndex( -1 );
            return;
        }

        if( index > maxIndex ) index = maxIndex;
        if( index < 0 )        index = 0;

        while( combo->count() > tfCount )
        {
            combo->removeItem( combo->count() - 1 );
        }

        for( int i = combo->count(); i < tfCount; ++i )
        {
            combo->addItem( QString( "%1%2" ).arg( prefix ).arg( i + 1 ) ); // NOTE:C1,C2... / O1,O2...
        }

        combo->setCurrentIndex( index );
    };

    syncCombo( ui->colorFunctionComboBox,   "C" );
    syncCombo( ui->opacityFunctionComboBox, "O" );

    if( m_is_operator )
    {
        const bool hasTF = ( tfCount > 0 );
        ui->exportPushButton->setEnabled( hasTF );
        ui->applyPushButton ->setEnabled( hasTF );
    }
}

// Color
void TransferFunctionEditor::onColorSynthesizerChanged( const QString &colorSynthesizer )
{
    if( !m_transfer_function ) return;
    m_transfer_function->setColorSynthesizer( colorSynthesizer.toUtf8().constData() );
}

void TransferFunctionEditor::onColorComboBoxChanged()
{
    updateUIFromUserInput( UpdateTarget::Color );
    updateUIFromServer( UpdateTarget::Color );
}

void TransferFunctionEditor::onColorFunctionVariableChanged( const QString& colorFunctionVariable )
{
    updateSelectedColorTransferFunction( ui->colorFunctionComboBox, [&]( TransferFunction::ColorTransferFunction& c )
                                        {
                                            c.variable = colorFunctionVariable.toUtf8().constData();
                                        } );
}

void TransferFunctionEditor::onColorFunctionVariableEditorClicked()
{
    if( !m_transfer_function ) return;
    int colorIndex = ui->colorFunctionComboBox->currentIndex();
    if( colorIndex >= 0 && colorIndex < static_cast<int>( m_transfer_function->count() ) )
    {
        m_variable_editor.setup( VariableEditor::COLOR, m_transfer_function );
        m_variable_editor.initialize();
        m_variable_editor.adjustSize();

        if( m_variable_editor.exec() == QDialog::Accepted )
        {
            QStandardItemModel* model = m_variable_editor.model();
            for( int i = 0; i < model->rowCount(); ++i )
            {
                QString var = model->item( i, 1 )->text();
                if( i < static_cast<int>( m_transfer_function->count() ) )
                {
                    auto& colorItem = m_transfer_function->at( i ).color;
                    colorItem.variable = var.toUtf8().constData();
                }
            }
            updateUIFromUserInput( UpdateTarget::Color );
        }
    }
}

void TransferFunctionEditor::onColorRangeModeRadioButtonClicked()
{
    updateSelectedColorTransferFunction( ui->colorFunctionComboBox, [&]( TransferFunction::ColorTransferFunction& c )
                                        {
                                            c.rangeMode = ui->colorUserDefinedMinMaxRadioButton->isChecked()
                                            ? TransferFunction::UserRange
                                            : TransferFunction::ServerSide;
                                        } );
}

void TransferFunctionEditor::onColorUserDefinedMinChanged( const double colorUserDefinedMin )
{
    updateSelectedColorTransferFunction( ui->colorFunctionComboBox, [&]( auto& c ) { c.userDefinedMinMax.first = colorUserDefinedMin; } );
}

void TransferFunctionEditor::onColorUserDefinedMaxChanged( const double colorUserDefinedMax )
{
    updateSelectedColorTransferFunction( ui->colorFunctionComboBox, [&]( auto& c ) { c.userDefinedMinMax.second = colorUserDefinedMax; } );
}

void TransferFunctionEditor::onColorMapEditorClicked()
{
    if( !m_transfer_function ) return;

    m_color_map_editor.adjustSize();
    m_color_map_editor.setDefaultColorMap( ui->colorMap->getColors() );

    if( m_color_map_editor.exec() == QDialog::Accepted )
    {
        updateSelectedColorTransferFunction( ui->colorFunctionComboBox, [&]( auto& c )
                                            {
                                                c.map = toStdVectorColors( m_color_map_editor.getColorMap() );
                                            } );
    }

    updateUIFromUserInput( UpdateTarget::Color );
}

// Opacity
void TransferFunctionEditor::onOpacitySynthesizerChanged( const QString &opacitySynthesizer )
{
    if( !m_transfer_function ) return;
    m_transfer_function->setOpacitySynthesizer( opacitySynthesizer.toUtf8().constData() );
}

void TransferFunctionEditor::onOpacityComboBoxChanged()
{
    updateUIFromUserInput( UpdateTarget::Opacity );
    updateUIFromServer( UpdateTarget::Opacity );
}

void TransferFunctionEditor::onOpacityFunctionVariableChanged( const QString& opacityFunctionVariable )
{
    updateSelectedOpacityTransferFunction( ui->opacityFunctionComboBox, [&]( TransferFunction::OpacityTransferFunction& c )
                                          {
                                              c.variable = opacityFunctionVariable.toUtf8().constData();
                                          } );
}

void TransferFunctionEditor::onOpacityFunctionVariableEditorClicked()
{
    if( !m_transfer_function ) return;
    int opacityIndex = ui->opacityFunctionComboBox->currentIndex();
    if( opacityIndex >= 0 && opacityIndex < static_cast<int>( m_transfer_function->count() ) )
    {
        m_variable_editor.setup( VariableEditor::OPACITY, m_transfer_function );
        m_variable_editor.initialize();
        m_variable_editor.adjustSize();

        if( m_variable_editor.exec() == QDialog::Accepted )
        {
            QStandardItemModel* model = m_variable_editor.model();
            for( int i = 0; i < model->rowCount(); ++i )
            {
                QString var = model->item( i, 1 )->text();
                if( i < static_cast<int>( m_transfer_function->count() ) )
                {
                    auto& opacityItem = m_transfer_function->at( i ).opacity;
                    opacityItem.variable = var.toUtf8().constData();
                }
            }
            updateUIFromUserInput( UpdateTarget::Opacity );
        }
    }
}

void TransferFunctionEditor::onOpacityRangeModeRadioButtonClicked()
{
    updateSelectedOpacityTransferFunction( ui->opacityFunctionComboBox, [&]( TransferFunction::OpacityTransferFunction& o )
                                          {
                                              o.rangeMode = ui->opacityUserDefinedMinMaxRadioButton->isChecked()
                                              ? TransferFunction::UserRange
                                              : TransferFunction::ServerSide;
                                          } );
}

void TransferFunctionEditor::onOpacityUserDefinedMinChanged( const double opacityUserDefinedMin )
{
    updateSelectedOpacityTransferFunction( ui->opacityFunctionComboBox, [&]( auto& o ) { o.userDefinedMinMax.first = opacityUserDefinedMin; } );
}

void TransferFunctionEditor::onOpacityUserDefinedMaxChanged( const double opacityUserDefinedMax )
{
    updateSelectedOpacityTransferFunction( ui->opacityFunctionComboBox, [&]( auto& o ) { o.userDefinedMinMax.second = opacityUserDefinedMax; } );
}

void TransferFunctionEditor::onOpacityMapEditorClicked()
{
    if( !m_transfer_function ) return;

    m_opacity_map_editor.adjustSize();
    m_opacity_map_editor.setDefaultOpacityMap( ui->opacityMap->getOpacities() );

    if( m_opacity_map_editor.exec() == QDialog::Accepted )
    {
        updateSelectedOpacityTransferFunction( ui->opacityFunctionComboBox, [&]( auto& o )
                                              {
                                                  o.map = toStdVectorOpacities( m_opacity_map_editor.getOpacityMap() );
                                              } );
    }

    updateUIFromUserInput( UpdateTarget::Opacity );
}

void TransferFunctionEditor::onExport()
{
    if( !m_transfer_function ) return;
    QString fileName = QFileDialog::getSaveFileName(
        this, tr( "Export Transfer Function File" ), "default.json", tr( "JSON Files (*.json *.JSON)" ) );
    if( fileName.isEmpty() ) return;
    if( QFileInfo( fileName ).suffix().isEmpty() ) fileName += ".json";

    try
    {
        if( !TransferFunctionFile::IsJsonPath( fileName.toStdString() ) )
            throw std::runtime_error( "Transfer function files must use the .json extension." );
        TransferFunctionFile::Document document;
        document.colorSynthesis = m_transfer_function->colorSynthesizer();
        document.opacitySynthesis = m_transfer_function->opacitySynthesizer();
        for( std::size_t i = 0; i < m_transfer_function->count(); ++i )
        {
            const auto& source = m_transfer_function->at( i );
            TransferFunctionFile::Item item;
            item.color.variable = source.color.variable;
            item.color.minimum = source.color.userDefinedMinMax.first;
            item.color.maximum = source.color.userDefinedMinMax.second;
            for( const auto& color : source.color.map )
            {
                item.color.values.push_back( color.red() );
                item.color.values.push_back( color.green() );
                item.color.values.push_back( color.blue() );
            }
            item.opacity.variable = source.opacity.variable;
            item.opacity.minimum = source.opacity.userDefinedMinMax.first;
            item.opacity.maximum = source.opacity.userDefinedMinMax.second;
            item.opacity.values.assign( source.opacity.map.begin(), source.opacity.map.end() );
            document.items.push_back( std::move( item ) );
        }
        const std::string contents = TransferFunctionFile::Serialize( document );
        QSaveFile file( fileName );
        if( !file.open( QIODevice::WriteOnly ) ||
            file.write( contents.data(), static_cast<qint64>( contents.size() ) ) != static_cast<qint64>( contents.size() ) ||
            !file.commit() )
            throw std::runtime_error( "Could not save transfer function JSON." );
    }
    catch( const std::exception& error )
    {
        QMessageBox::warning( this, tr( "Transfer Function Editor" ), QString::fromUtf8( error.what() ) );
    }
}

void TransferFunctionEditor::onImport()
{
    if( !m_transfer_function ) return;
    const QString fileName = QFileDialog::getOpenFileName(
        this, tr( "Import Transfer Function File" ), ".", tr( "JSON Files (*.json *.JSON)" ) );
    if( fileName.isEmpty() ) return;

    try
    {
        if( !TransferFunctionFile::IsJsonPath( fileName.toStdString() ) )
            throw std::runtime_error( "Transfer function files must use the .json extension." );
        QFile file( fileName );
        if( !file.open( QIODevice::ReadOnly ) )
            throw std::runtime_error( "Could not open transfer function JSON." );
        const QByteArray contents = file.readAll();
        if( file.error() != QFileDevice::NoError )
            throw std::runtime_error( "Could not read transfer function JSON." );
        const auto document = TransferFunctionFile::FromJson(
            nlohmann::json::parse( contents.constData(), contents.constData() + contents.size() ) );
        TransferFunction imported;
        imported.setColorSynthesizer( document.colorSynthesis );
        imported.setOpacitySynthesizer( document.opacitySynthesis );
        for( const auto& source : document.items )
        {
            TransferFunction::Item item{};
            item.color.variable = source.color.variable;
            item.color.rangeMode = TransferFunction::UserRange;
            item.color.userDefinedMinMax = { source.color.minimum, source.color.maximum };
            item.color.histogram.assign( TransferFunctionFile::Resolution, 0 );
            for( std::size_t j = 0; j < source.color.values.size(); j += 3 )
                item.color.map.emplace_back( static_cast<kvs::UInt8>( source.color.values[j] ),
                                             static_cast<kvs::UInt8>( source.color.values[j + 1] ),
                                             static_cast<kvs::UInt8>( source.color.values[j + 2] ) );
            item.opacity.variable = source.opacity.variable;
            item.opacity.rangeMode = TransferFunction::UserRange;
            item.opacity.userDefinedMinMax = { source.opacity.minimum, source.opacity.maximum };
            item.opacity.map.assign( source.opacity.values.begin(), source.opacity.values.end() );
            item.opacity.histogram.assign( TransferFunctionFile::Resolution, 0 );
            imported.addTransferFunction( item );
        }

        // Commit only after validating and constructing the entire snapshot.
        // UI refresh must not round the imported ranges through valueChanged.
        const QSignalBlocker numberBlocker( ui->numberOfTransferFunctionSpinBox );
        const QSignalBlocker colorComboBlocker( ui->colorFunctionComboBox );
        const QSignalBlocker opacityComboBlocker( ui->opacityFunctionComboBox );
        const QSignalBlocker colorVariableBlocker( ui->colorFunctionVariableLineEdit );
        const QSignalBlocker opacityVariableBlocker( ui->opacityFunctionVariableLineEdit );
        const QSignalBlocker colorMinBlocker( ui->colorUserDefinedMinDoubleSpinBox );
        const QSignalBlocker colorMaxBlocker( ui->colorUserDefinedMaxDoubleSpinBox );
        const QSignalBlocker opacityMinBlocker( ui->opacityUserDefinedMinDoubleSpinBox );
        const QSignalBlocker opacityMaxBlocker( ui->opacityUserDefinedMaxDoubleSpinBox );
        *m_transfer_function = std::move( imported );
        ui->numberOfTransferFunctionSpinBox->setValue( static_cast<int>( document.items.size() ) );
        onNumberOfTransferFunctionValueChanged( static_cast<int>( document.items.size() ) );
        ui->colorSynthesizerLineEdit->setText( QString::fromStdString( document.colorSynthesis ) );
        ui->opacitySynthesizerLineEdit->setText( QString::fromStdString( document.opacitySynthesis ) );
        updateUIFromUserInput( UpdateTarget::Both );
        updateUIFromServer( UpdateTarget::Both );
    }
    catch( const std::exception& error )
    {
        QMessageBox::warning( this, tr( "Transfer Function Editor" ), QString::fromUtf8( error.what() ) );
    }
}

void TransferFunctionEditor::onApply()
{
    applyChanges();
}

// GUIとMCPで共用するApply。差分がないか、送信できた場合はtrueを返す。
bool TransferFunctionEditor::applyChanges()
{
    if( !m_web_sockets->isConnected() || !m_transfer_function ) return false;

    if( !m_has_last_sent )
    {
        // NOTE:初回接続時にもし差分がなかった場合の処理
        // 未実装です、必要になる場面はないかもしれません。
        return false;
    }

    auto nearlyEqual = []( double a, double b )
    {
        const double eps = 1e-12;
        return std::abs(a - b) <= eps;
    };

    auto sameColorMap = []( const std::vector<kvs::RGBColor>& a, const std::vector<kvs::RGBColor>& b ) -> bool
    {
        if( a.size() != b.size() ) return false;
        for( std::size_t i = 0; i < a.size(); ++i )
        {
            if( a[i].red()   != b[i].red() )   return false;
            if( a[i].green() != b[i].green() ) return false;
            if( a[i].blue()  != b[i].blue() )  return false;
        }
        return true;
    };

    auto sameOpacityMap = []( const std::vector<float>& a,
                             const std::vector<float>& b ) -> bool
    {
        if( a.size() != b.size() ) return false;
        for( std::size_t i = 0; i < a.size(); ++i )
        {
            if( std::abs( (double)a[i] - (double)b[i] ) > 1e-7 ) return false;
        }
        return true;
    };

    const int curCount  = static_cast<int>( m_transfer_function->count() );
    const int prevCount = static_cast<int>( m_last_sent_tf.count() );

    QJsonObject transferFunctionParameter;
    transferFunctionParameter[QString::fromUtf8( Protocol::Key::Event )] = QString::fromUtf8( Protocol::Events::TransferFunctionParameter );

    if( curCount != prevCount )
    {
        transferFunctionParameter[QString::fromUtf8( Protocol::Key::TFNumber )] = curCount;
    }

    // Synthesizer 差分
    const QString curColorSynth    = QString::fromUtf8( m_transfer_function->colorSynthesizer() );
    const QString curOpacitySynth  = QString::fromUtf8( m_transfer_function->opacitySynthesizer() );
    const QString prevColorSynth   = QString::fromUtf8( m_last_sent_tf.colorSynthesizer() );
    const QString prevOpacitySynth = QString::fromUtf8( m_last_sent_tf.opacitySynthesizer() );

    if( curColorSynth != prevColorSynth )
        transferFunctionParameter[QString::fromUtf8( Protocol::Key::ColorSynthesizer )] = curColorSynth;

    if( curOpacitySynth != prevOpacitySynth )
        transferFunctionParameter[QString::fromUtf8( Protocol::Key::OpacitySynthesizer )] = curOpacitySynth;

    QJsonArray patches;
    TransferFunction sentSettings = *m_transfer_function;

    for( int i = 0; i < curCount; ++i )
    {
        QJsonObject patch;
        patch[QString::fromUtf8( Protocol::Key::Index )] = i;

        const bool full = ( i >= prevCount );

        const auto& curItem = m_transfer_function->at( i );
        const auto* prevItem = full ? nullptr : &m_last_sent_tf.at( i );
        auto& sentItem = sentSettings.at( i );

        const QString kColorVariable      = QString::fromUtf8( Protocol::Key::ColorVariable );
        const QString kColorRangeMode     = QString::fromUtf8( Protocol::Key::ColorRangeMode );
        const QString kColorUserRangeMin  = QString::fromUtf8( Protocol::Key::ColorUserRangeMin );
        const QString kColorUserRangeMax  = QString::fromUtf8( Protocol::Key::ColorUserRangeMax );
        const QString kColorMap           = QString::fromUtf8( Protocol::Key::ColorMap );

        const QString kOpacityVariable    = QString::fromUtf8( Protocol::Key::OpacityVariable );
        const QString kOpacityRangeMode   = QString::fromUtf8( Protocol::Key::OpacityRangeMode );
        const QString kOpacityUserRangeMin= QString::fromUtf8( Protocol::Key::OpacityUserRangeMin );
        const QString kOpacityUserRangeMax= QString::fromUtf8( Protocol::Key::OpacityUserRangeMax );
        const QString kOpacityMap         = QString::fromUtf8( Protocol::Key::OpacityMap );

        // Color
        if( full || curItem.color.variable != prevItem->color.variable )
            patch[kColorVariable] = QString::fromUtf8( curItem.color.variable );

        if( full || curItem.color.rangeMode != prevItem->color.rangeMode )
            patch[kColorRangeMode] = (int)curItem.color.rangeMode;

        if( full || !nearlyEqual( curItem.color.userDefinedMinMax.first, prevItem->color.userDefinedMinMax.first ) )
            patch[kColorUserRangeMin] = curItem.color.userDefinedMinMax.first;
        else
            sentItem.color.userDefinedMinMax.first = prevItem->color.userDefinedMinMax.first;

        if( full || !nearlyEqual( curItem.color.userDefinedMinMax.second, prevItem->color.userDefinedMinMax.second ) )
            patch[kColorUserRangeMax] = curItem.color.userDefinedMinMax.second;
        else
            sentItem.color.userDefinedMinMax.second = prevItem->color.userDefinedMinMax.second;

        // ColorMap(Range変更では送らない)
        if( full || !sameColorMap(curItem.color.map, prevItem->color.map) )
        {
            QJsonArray colorArray;
            const auto& cmap = curItem.color.map;
            for( const auto& c : cmap )
            {
                QJsonArray rgb;
                rgb.append( c.red() );
                rgb.append( c.green() );
                rgb.append( c.blue() );
                colorArray.append( rgb );
            }
            patch[kColorMap] = colorArray;
        }

        // Opacity
        if( full || curItem.opacity.variable != prevItem->opacity.variable )
            patch[kOpacityVariable] = QString::fromUtf8( curItem.opacity.variable );

        if( full || curItem.opacity.rangeMode != prevItem->opacity.rangeMode )
            patch[kOpacityRangeMode] = (int)curItem.opacity.rangeMode;

        if( full || !nearlyEqual( curItem.opacity.userDefinedMinMax.first, prevItem->opacity.userDefinedMinMax.first ) )
            patch[kOpacityUserRangeMin] = curItem.opacity.userDefinedMinMax.first;
        else
            sentItem.opacity.userDefinedMinMax.first = prevItem->opacity.userDefinedMinMax.first;

        if( full || !nearlyEqual( curItem.opacity.userDefinedMinMax.second, prevItem->opacity.userDefinedMinMax.second ) )
            patch[kOpacityUserRangeMax] = curItem.opacity.userDefinedMinMax.second;
        else
            sentItem.opacity.userDefinedMinMax.second = prevItem->opacity.userDefinedMinMax.second;

        // OpacityMap(Range変更では送らない)
        if( full || !sameOpacityMap(curItem.opacity.map, prevItem->opacity.map) )
        {
            QJsonArray opacityArray;
            const auto& omap = curItem.opacity.map;
            for( float v : omap ) opacityArray.append( v );
            patch[kOpacityMap] = opacityArray;
        }
        else
        {
            sentItem.opacity.map = prevItem->opacity.map;
        }

        if( patch.keys().size() > 1 )
            patches.append( patch );
    }

    const bool hasAnyPatch = !patches.isEmpty();
    const bool hasMeta =
        transferFunctionParameter.contains( QString::fromUtf8( Protocol::Key::TFNumber ) ) ||
        transferFunctionParameter.contains(QString::fromUtf8(Protocol::Key::ColorSynthesizer)) ||
        transferFunctionParameter.contains(QString::fromUtf8(Protocol::Key::OpacitySynthesizer));

    if( !hasAnyPatch && !hasMeta )
    {
        // NOTE:変更がない
        return true;
    }

    transferFunctionParameter[QString::fromUtf8( Protocol::Key::Data )] = patches;

    const auto sent = m_web_sockets->text()->sendTextMessage(
        QJsonDocument( transferFunctionParameter ).toJson( QJsonDocument::Compact ) );
    if( sent <= 0 ) return false;

    // NOTE:最終送信内容の更新
    updateSentSettings( sentSettings );

    emit transferFunctionUpdate();
    // qDebug().noquote() << "[TransferFunctionEditor::onApply] diff(pretty):\n" << QJsonDocument( transferFunctionParameter ).toJson( QJsonDocument::Indented );
    return true;
}
