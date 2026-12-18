#ifndef JSONKEYS_H
#define JSONKEYS_H
#include <string_view>
namespace Protocol
{
namespace Key
{
inline constexpr std::string_view Event                     = "Event";
inline constexpr std::string_view UserID                    = "UserID";
inline constexpr std::string_view LoggedInUserIDs           = "LoggedInUserIDs";
inline constexpr std::string_view OperatorID                = "OperatorID";
inline constexpr std::string_view IsOperator                = "IsOperator";

// Transfer Operator
inline constexpr std::string_view TargetID                  = "TargetID";

// Transfer Operator
inline constexpr std::string_view OldOperatorID             = "OldOperatorID";
inline constexpr std::string_view NewOperatorID             = "NewOperatorID";

// Volume Data File Path
inline constexpr std::string_view VolumeDataFilePath        = "VolumeDataFilePath";

// Transfer Function File Path
inline constexpr std::string_view TransferFunctionFilePath  = "TransferFunctionFilePath";
inline constexpr std::string_view CamConnectivityFilePath   = "CamConnectivityFilePath";
inline constexpr std::string_view SlacModeFilePattern       = "SlacModeFilePattern";
inline constexpr std::string_view RequestId                 = "RequestId";
inline constexpr std::string_view Status                    = "Status";
inline constexpr std::string_view Message                   = "Message";
inline constexpr std::string_view RequiredFileType          = "RequiredFileType";

// Initialize Parameter
inline constexpr std::string_view VizMode                   = "VizMode";
inline constexpr std::string_view SamplingType              = "SamplingType";
inline constexpr std::string_view TransferFunctionParameter = "TransferFunctionParameter";
inline constexpr std::string_view EnsembleTransferFunctionParameter = "EnsembleTransferFunctionParameter";
inline constexpr std::string_view GlyphParameter            = "GlyphParameter";
inline constexpr std::string_view PlotOverLineParameter     = "PlotOverLineParameter";
inline constexpr std::string_view PlotOverTimeParameter     = "PlotOverTimeParameter";

// Update IS TimeStep
inline constexpr std::string_view UpdateMaxTimeStep         = "UpdateMaxTimeStep";

// Chat
inline constexpr std::string_view Text                      = "Text";

// Share View
inline constexpr std::string_view Matrix                    = "Matrix";

// Share Point
inline constexpr std::string_view X                         = "X";
inline constexpr std::string_view Y                         = "Y";
inline constexpr std::string_view Z                         = "Z";
inline constexpr std::string_view Dx                        = "Dx";
inline constexpr std::string_view Dy                        = "Dy";
inline constexpr std::string_view Dz                        = "Dz";

// ObjectEditor
inline constexpr std::string_view Objects                   = "Objects";
inline constexpr std::string_view UUID                      = "UUID"; // FIXME:リモートファイルダイアログと重複している。
inline constexpr std::string_view Deleted                   = "Deleted";
inline constexpr std::string_view FocusUUID                 = "FocusUUID";
inline constexpr std::string_view TmpIsDisplay              = "TmpIsDisplay";
inline constexpr std::string_view IsDisplay                 = "IsDisplay";
inline constexpr std::string_view TmpIsKeepInitial          = "TmpIsKeepInitial";
inline constexpr std::string_view IsKeepInitial             = "IsKeepInitial";
inline constexpr std::string_view TmpIsKeepFinal            = "TmpIsKeepFinal";
inline constexpr std::string_view IsKeepFinal               = "IsKeepFinal";
inline constexpr std::string_view TmpIsFocus                = "TmpIsFocus";
inline constexpr std::string_view IsFocus                   = "IsFocus";
inline constexpr std::string_view TmpParticleLimit          = "TmpParticleLimit";
inline constexpr std::string_view ParticleLimit             = "ParticleLimit";
inline constexpr std::string_view IsEnsemble                = "IsEnsemble";
// inline constexpr std::string_view TmpExtraOpacityFactor     = "TmpExtraOpacityFactor";
// inline constexpr std::string_view ExtraOpacityFactor        = "ExtraOpacityFactor";
inline constexpr std::string_view TmpCoordinateX            = "TmpCoordinateX";
inline constexpr std::string_view CoordinateX               = "CoordinateX";
inline constexpr std::string_view TmpCoordinateY            = "TmpCoordinateY";
inline constexpr std::string_view CoordinateY               = "CoordinateY";
inline constexpr std::string_view TmpCoordinateZ            = "TmpCoordinateZ";
inline constexpr std::string_view CoordinateZ               = "CoordinateZ";
inline constexpr std::string_view IsExport                  = "IsExport";
inline constexpr std::string_view ExportDirectory           = "ExportDirectory";
inline constexpr std::string_view TmpPolygonColor           = "TmpPolygonColor";
inline constexpr std::string_view PolygonColor              = "PolygonColor";
inline constexpr std::string_view TmpPolygonOpacity         = "TmpPolygonOpacity";
inline constexpr std::string_view PolygonOpacity            = "PolygonOpacity";
inline constexpr std::string_view CurrentMinObjectCoord     = "CurrentMinObjectCoord";
inline constexpr std::string_view CurrentMaxObjectCoord     = "CurrentMaxObjectCoord";
inline constexpr std::string_view ResultMinObjectCoords     = "ResultMinObjectCoords";
inline constexpr std::string_view ResultMaxObjectCoords     = "ResultMaxObjectCoords";
inline constexpr std::string_view CurrentImportedTimeStep   = "CurrentImportedTimeStep";
inline constexpr std::string_view NeedSameTimeStepReplace   = "NeedSameTimeStepReplace";

// TransferFunctionEditor
inline constexpr std::string_view NumberOfTransferFunction  = "NumberOfTransferFunction";
inline constexpr std::string_view TFNumber                          = "TFNumber";
inline constexpr std::string_view Index                     = "Index";
inline constexpr std::string_view Data                      = "Data";
inline constexpr std::string_view ColorSynthesizer          = "ColorSynthesizer";
inline constexpr std::string_view OpacitySynthesizer        = "OpacitySynthesizer";
inline constexpr std::string_view ColorFunction             = "ColorFunction";
inline constexpr std::string_view ColorVariable             = "ColorVariable";
inline constexpr std::string_view ColorRangeMode            = "ColorRangeMode";
inline constexpr std::string_view ColorUserRangeMin         = "ColorUserRangeMin";
inline constexpr std::string_view ColorUserRangeMax         = "ColorUserRangeMax";
inline constexpr std::string_view ColorServerRangeMin       = "ColorServerRangeMin";
inline constexpr std::string_view ColorServerRangeMax       = "ColorServerRangeMax";
inline constexpr std::string_view ColorMap                  = "ColorMap";
inline constexpr std::string_view R                         = "R";
inline constexpr std::string_view G                         = "G";
inline constexpr std::string_view B                         = "B";
inline constexpr std::string_view ColorHistogram            = "ColorHistogram";
inline constexpr std::string_view OpacityFunction           = "OpacityFunction";
inline constexpr std::string_view OpacityVariable           = "OpacityVariable";
inline constexpr std::string_view OpacityRangeMode          = "OpacityRangeMode";
inline constexpr std::string_view OpacityUserRangeMin       = "OpacityUserRangeMin";
inline constexpr std::string_view OpacityUserRangeMax       = "OpacityUserRangeMax";
inline constexpr std::string_view OpacityServerRangeMin     = "OpacityServerRangeMin";
inline constexpr std::string_view OpacityServerRangeMax     = "OpacityServerRangeMax";
inline constexpr std::string_view OpacityMap                = "OpacityMap";
inline constexpr std::string_view OpacityHistogram          = "OpacityHistogram";

// EnsembleTransferFunctionEditor
inline constexpr std::string_view Statistic                 = "Statistic";
inline constexpr std::string_view EnsembleVariable          = "EnsembleVariable";
inline constexpr std::string_view EnsembleUserRangeMode     = "EnsembleUserRangeMode";
inline constexpr std::string_view EnsembleUserRangeMin      = "EnsembleUserRangeMin";
inline constexpr std::string_view EnsembleUserRangeMax      = "EnsembleUserRangeMax";
inline constexpr std::string_view EnsembleServerRangeMin    = "EnsembleServerRangeMin";
inline constexpr std::string_view EnsembleServerRangeMax    = "EnsembleServerRangeMax";
inline constexpr std::string_view EnsembleColorMap          = "EnsembleColorMap";
inline constexpr std::string_view EnsembleOpacityMap        = "EnsembleOpacityMap";
inline constexpr std::string_view EnsembleHistogram         = "EnsembleHistogram";
inline constexpr std::string_view LogScaleStatistics        = "LogScaleStatistics";
inline constexpr std::string_view NumEnsemble               = "NumEnsemble";
inline constexpr std::string_view MemberOutput              = "MemberOutput";

// Repetition Level Control
inline constexpr std::string_view RepeatLevel               = "RepeatLevel";

// MCPファイル通信
inline constexpr std::string_view McpCommand                = "Command";
inline constexpr std::string_view McpArguments              = "Arguments";
inline constexpr std::string_view McpIpAddress              = "IpAddress";
inline constexpr std::string_view McpConnected              = "Connected";
inline constexpr std::string_view McpConnection             = "Connection";
inline constexpr std::string_view McpConnectedState         = "Connected";
inline constexpr std::string_view McpInitialized            = "Initialized";
inline constexpr std::string_view McpInitializationPending  = "InitializationPending";
inline constexpr std::string_view McpHost                   = "Host";
inline constexpr std::string_view McpPort                   = "Port";
inline constexpr std::string_view McpInitialization         = "Initialization";
inline constexpr std::string_view McpMode                   = "Mode";
inline constexpr std::string_view McpSamplingType           = "SamplingType";
inline constexpr std::string_view McpVolumeDataFilePath     = "VolumeDataFilePath";
inline constexpr std::string_view McpTransferFunctionFilePath = "TransferFunctionFilePath";
inline constexpr std::string_view McpUserId                 = "UserID";
inline constexpr std::string_view McpLoggedInUserIds        = "LoggedInUserIDs";
inline constexpr std::string_view McpOperatorId             = "OperatorID";
inline constexpr std::string_view McpChatLog                = "ChatLog";
inline constexpr std::string_view McpShareList              = "ShareList";
inline constexpr std::string_view McpView                   = "View";
inline constexpr std::string_view McpDisconnected           = "Disconnected";
inline constexpr std::string_view McpServerPointObjectRegistered = "ServerPointObjectRegistered";
inline constexpr std::string_view McpObjectRegistered      = "ObjectRegistered";
inline constexpr std::string_view McpIncludeMaps                    = "IncludeMaps";
inline constexpr std::string_view McpUseTransferFunctionFile       = "UseTransferFunctionFile";
inline constexpr std::string_view McpSupportedCommands             = "SupportedCommands";
inline constexpr std::string_view McpFeatures                      = "Features";
inline constexpr std::string_view McpTransferFunctionTracking      = "TransferFunctionTracking";
inline constexpr std::string_view McpIncludeHistograms              = "IncludeHistograms";
inline constexpr std::string_view McpRedExpression                  = "RedExpression";
inline constexpr std::string_view McpGreenExpression                = "GreenExpression";
inline constexpr std::string_view McpBlueExpression                 = "BlueExpression";
inline constexpr std::string_view McpStartColor                     = "StartColor";
inline constexpr std::string_view McpMiddleColor                    = "MiddleColor";
inline constexpr std::string_view McpEndColor                       = "EndColor";
inline constexpr std::string_view McpTransferFunctionEditor         = "TransferFunctionEditor";
inline constexpr std::string_view McpTransferFunctionCount          = "Number";
inline constexpr std::string_view McpTransferFunctions              = "TransferFunctions";
inline constexpr std::string_view McpTransferFunctionIndex          = "TFIndex";
inline constexpr std::string_view McpColorFunctionSynthesizer       = "ColorFunctionSynthesizer";
inline constexpr std::string_view McpOpacityFunctionSynthesizer     = "OpacityFunctionSynthesizer";
inline constexpr std::string_view McpTransferFunctionColor          = "Color";
inline constexpr std::string_view McpTransferFunctionOpacity        = "Opacity";
inline constexpr std::string_view McpTransferFunctionName           = "Name";
inline constexpr std::string_view McpTransferFunctionVariable       = "Variable";
inline constexpr std::string_view McpTransferFunctionRange          = "Range";
inline constexpr std::string_view McpTransferFunctionUserMin        = "UserMin";
inline constexpr std::string_view McpTransferFunctionUserMax        = "UserMax";
inline constexpr std::string_view McpTransferFunctionServerMin      = "ServerMin";
inline constexpr std::string_view McpTransferFunctionServerMax      = "ServerMax";
inline constexpr std::string_view McpTransferFunctionMap            = "Map";
inline constexpr std::string_view McpTransferFunctionHistogram      = "Histogram";
inline constexpr std::string_view McpApplied                = "Applied";
inline constexpr std::string_view McpSentRevision           = "SentRevision";
inline constexpr std::string_view McpStatisticsSource       = "StatisticsSource";
inline constexpr std::string_view McpDataRequestId          = "DataRequestId";
inline constexpr std::string_view McpVolumeUuid             = "VolumeUuid";
inline constexpr std::string_view McpDisplayedFrame         = "DisplayedFrame";
inline constexpr std::string_view McpFrameId                = "FrameId";
inline constexpr std::string_view McpConnectionReason       = "Reason";
inline constexpr std::string_view McpRepetitionLevel        = "RepetitionLevel";
inline constexpr std::string_view McpAnimationControl      = "AnimationControl";
inline constexpr std::string_view McpAnimationCapture      = "ImageCapture";
inline constexpr std::string_view McpAnimationImageFileName = "ImageFileName";
inline constexpr std::string_view McpAnimationInterpolation = "Interpolation";
inline constexpr std::string_view McpTotalKeyFrames         = "TotalKeyFrames";
inline constexpr std::string_view McpTotalAnimationFrames   = "TotalAnimationFrames";
inline constexpr std::string_view McpAnimationPlaying      = "Playing";
inline constexpr std::string_view McpAnimationFilePath     = "FilePath";
inline constexpr std::string_view McpPointSize              = "PointSize";
inline constexpr std::string_view McpPreferenceCaption     = "Caption";
inline constexpr std::string_view McpPreferenceOrientationType = "OrientationType";
inline constexpr std::string_view McpPreferenceAxisType    = "AxisType";
inline constexpr std::string_view McpPreferenceBoxType     = "BoxType";
inline constexpr std::string_view McpPreferenceColor       = "Color";
inline constexpr std::string_view McpPreferenceShowFps     = "ShowFps";
inline constexpr std::string_view McpPreferenceShowTimeStep = "ShowTimeStep";
inline constexpr std::string_view McpColorMapBarState      = "ColorMapBar";
inline constexpr std::string_view McpOrientationAxisState  = "OrientationAxis";
inline constexpr std::string_view McpBackgroundColorState  = "BackgroundColor";
inline constexpr std::string_view McpLabelsState           = "Labels";
inline constexpr std::string_view McpFontColorState        = "FontColor";
inline constexpr std::string_view McpDisplayResult         = "Display";
inline constexpr std::string_view McpCaptionResult         = "Caption";
inline constexpr std::string_view McpOrientationTypeResult = "OrientationType";
inline constexpr std::string_view McpAxisTypeResult        = "AxisType";
inline constexpr std::string_view McpBoxTypeResult         = "BoxType";
inline constexpr std::string_view McpColorResult           = "Color";
inline constexpr std::string_view McpShowFpsResult         = "ShowFps";
inline constexpr std::string_view McpShowTimeStepResult    = "ShowTimeStep";
inline constexpr std::string_view McpShading                = "Shading";
inline constexpr std::string_view McpShadingType            = "ShadingType";
inline constexpr std::string_view McpShadingAmbient         = "Ambient";
inline constexpr std::string_view McpShadingDiffuse         = "Diffuse";
inline constexpr std::string_view McpShadingSpecular        = "Specular";
inline constexpr std::string_view McpShadingShininess       = "Shininess";
inline constexpr std::string_view McpTranslation            = "Translation";
inline constexpr std::string_view McpScale                  = "Scale";
inline constexpr std::string_view McpRotation               = "Rotation";
inline constexpr std::string_view McpXAxis                  = "XAxis";
inline constexpr std::string_view McpYAxis                  = "YAxis";
inline constexpr std::string_view McpZAxis                  = "ZAxis";
inline constexpr std::string_view McpButton                 = "Button";
inline constexpr std::string_view McpPlayBackControl        = "PlayBackControl";
inline constexpr std::string_view McpPlay                   = "Play";
inline constexpr std::string_view McpReverse                = "Reverse";
inline constexpr std::string_view McpKeepLast               = "KeepLast";
inline constexpr std::string_view McpLoop                   = "Loop";
inline constexpr std::string_view McpDataRequestPending     = "DataRequestPending";
inline constexpr std::string_view McpChecked                = "Checked";
inline constexpr std::string_view McpParameter              = "Parameter";
inline constexpr std::string_view McpValue                  = "Value";
inline constexpr std::string_view McpChanged                = "Changed";
inline constexpr std::string_view McpImageData              = "ImageData";
inline constexpr std::string_view McpWidth                  = "Width";
inline constexpr std::string_view McpHeight                 = "Height";
inline constexpr std::string_view McpImageWidth             = McpWidth;
inline constexpr std::string_view McpImageHeight            = McpHeight;
inline constexpr std::string_view McpViewportWidth          = "Width";
inline constexpr std::string_view McpViewportHeight         = "Height";
inline constexpr std::string_view McpColorMapPresets        = "ColorMapPresets";
inline constexpr std::string_view McpColorMapPreset         = "ColorMapPreset";
inline constexpr std::string_view McpExpression             = "Expression";
inline constexpr std::string_view McpMinOpacity             = "MinOpacity";
inline constexpr std::string_view McpMaxOpacity             = "MaxOpacity";
inline constexpr std::string_view McpControlPoints          = "ControlPoints";
inline constexpr std::string_view McpColorMapSelector       = "ColorMapSelector";
inline constexpr std::string_view McpColorMapSelectedLabel  = "SelectedLabel";
inline constexpr std::string_view McpColorMapSelectedIndex  = "SelectedIndex";
inline constexpr std::string_view McpColorMapSelectorIndex  = "Index";

// GlyphEditor
inline constexpr std::string_view GlyphRefreshProtocolVersion = "GlyphRefreshProtocolVersion";
inline constexpr std::string_view McpGlyph = "Glyph";
inline constexpr std::string_view McpGlyphType = "Type";
inline constexpr std::string_view McpGlyphScaleFactor = "ScaleFactor";
inline constexpr std::string_view McpGlyphDirection1 = "Direction1";
inline constexpr std::string_view McpGlyphDirection2 = "Direction2";
inline constexpr std::string_view McpGlyphDirection3 = "Direction3";
inline constexpr std::string_view McpGlyphSizeMode = "SizeMode";
inline constexpr std::string_view McpGlyphSizeVariables = "SizeVariables";
inline constexpr std::string_view McpGlyphDistributionMode = "DistributionMode";
inline constexpr std::string_view McpGlyphNumberOfSamplePoints = "NumberOfSamplePoints";
inline constexpr std::string_view McpGlyphSeed = "Seed";
inline constexpr std::string_view McpGlyphStride = "Stride";
inline constexpr std::string_view McpGlyphColorMap = "ColorMap";
inline constexpr std::string_view McpGlyphColorMapRgb = "ColorMapRgb";
inline constexpr std::string_view McpGlyphColorMode = "ColorMode";
inline constexpr std::string_view McpGlyphColorVariables = "ColorVariables";
inline constexpr std::string_view Type                      = "Type"; // FIXME:リモートファイルダイアログと重複している。
inline constexpr std::string_view ScaleFactor               = "ScaleFactor";
inline constexpr std::string_view Direction1                = "Direction1";
inline constexpr std::string_view Direction2                = "Direction2";
inline constexpr std::string_view Direction3                = "Direction3";
inline constexpr std::string_view SizeMode                  = "SizeMode";
inline constexpr std::string_view SizeVariables             = "SizeVariables";
inline constexpr std::string_view DistributionMode          = "DistributionMode";
inline constexpr std::string_view NumberOfSamplePoints      = "NumberOfSamplePoints";
inline constexpr std::string_view Seed                      = "Seed";
inline constexpr std::string_view Stride                    = "Stride";
inline constexpr std::string_view ColorDataMode             = "ColorDataMode";
inline constexpr std::string_view ColorDataVariables        = "ColorDataVariables";

// PlotOverLineEditor
inline constexpr std::string_view Enable                    = "Enable";
inline constexpr std::string_view Resolution                = "Resolution";
inline constexpr std::string_view Target                    = "Target";
inline constexpr std::string_view StartCoords               = "StartCoords";
inline constexpr std::string_view EndCoords                 = "EndCoords";
inline constexpr std::string_view ValueOnLine               = "ValueOnLine";
inline constexpr std::string_view XAxis                     = "XAxis";
inline constexpr std::string_view Mask                      = "Mask";
inline constexpr std::string_view McpPlotOverLine           = "PlotOverLine";
inline constexpr std::string_view McpPlotHasUnappliedChanges = "HasUnappliedChanges";
inline constexpr std::string_view McpPlotResolution         = "Resolution";
inline constexpr std::string_view McpPlotStartPoint         = "StartPoint";
inline constexpr std::string_view McpPlotEndPoint           = "EndPoint";
inline constexpr std::string_view McpPlotHasResult          = "HasResult";
inline constexpr std::string_view McpPlotXAxis              = "XAxis";
inline constexpr std::string_view McpPlotValueOnLine        = "ValueOnLine";

// PlotOverTimeEditor
// Optional CS metadata; legacy IS Samples remain supported.
inline constexpr std::string_view AppliedObservation        = "AppliedObservation";
inline constexpr std::string_view Observation               = "Observation";
inline constexpr std::string_view DatasetId                 = "DatasetId";
inline constexpr std::string_view CalculationState          = "CalculationState";
inline constexpr std::string_view SampleState               = "SampleState";
inline constexpr std::string_view Snapshot                  = "Snapshot";
inline constexpr std::string_view ApplyId                   = "ApplyId";
inline constexpr std::string_view RangeStart                = "RangeStart";
inline constexpr std::string_view RangeEnd                  = "RangeEnd";
inline constexpr std::string_view Coords                    = "Coords";
inline constexpr std::string_view ValueOnTime               = "ValueOnTime";
inline constexpr std::string_view Samples                   = "Samples";
inline constexpr std::string_view McpPlotOverTime           = "PlotOverTime";
inline constexpr std::string_view McpPlotEnabled            = "Enabled";
inline constexpr std::string_view McpPlotVariable           = "Variable";
inline constexpr std::string_view McpPlotCoords             = "Coords";
inline constexpr std::string_view McpPlotTranslation        = "Translation";
inline constexpr std::string_view McpPlotTimeStepCount      = "TimeStepCount";
inline constexpr std::string_view McpPlotRequestedCount     = "RequestedCount";
inline constexpr std::string_view McpPlotReturnedCount      = "ReturnedCount";
inline constexpr std::string_view McpPlotSamples            = "Samples";
inline constexpr std::string_view McpPlotTimeStep           = "TimeStep";
inline constexpr std::string_view McpPlotValues             = "Values";

inline constexpr std::string_view TimeStep                  = "TimeStep";

// RemoteFileDialog
inline constexpr std::string_view Path                      = "Path";
inline constexpr std::string_view Page                      = "Page";
inline constexpr std::string_view PerPage                   = "PerPage";
inline constexpr std::string_view Files                     = "Files";
inline constexpr std::string_view Name                      = "Name";
inline constexpr std::string_view IsParent                  = "IsParent";
inline constexpr std::string_view HasNext                   = "HasNext";

// SelectedFile
inline constexpr std::string_view File                      = "File";
inline constexpr std::string_view Extension                 = "Extension";
inline constexpr std::string_view Directory                 = "Directory";
inline constexpr std::string_view Format                    = "Format";
inline constexpr std::string_view MinObjectCoord            = "MinObjectCoord";
inline constexpr std::string_view MaxObjectCoord            = "MaxObjectCoord";
inline constexpr std::string_view MinExternalCoord          = "MinExternalCoord";
inline constexpr std::string_view MaxExternalCoord          = "MaxExternalCoord";

inline constexpr std::string_view NumberOfVector            = "NumberOfVector";
inline constexpr std::string_view NumberOfElements          = "NumberOfElements";
inline constexpr std::string_view NumberOfSubvolume         = "NumberOfSubvolume";
inline constexpr std::string_view NumberOfNodes             = "NumberOfNodes";
inline constexpr std::string_view ElementType               = "ElementType";
inline constexpr std::string_view FileType                  = "FileType";
inline constexpr std::string_view StepNumber                = "StepNumber";

inline constexpr std::string_view NextTimeStep              = "NextTimeStep";
inline constexpr std::string_view MinLimit                  = "MinLimit";
inline constexpr std::string_view MaxLimit                  = "MaxLimit";
inline constexpr std::string_view McpEstimatedParticleNumber = "EstimatedParticleNumber";
}

namespace Events
{
inline constexpr std::string_view McpSetGlyphParameter          = "SetGlyphParameter";
inline constexpr std::string_view McpGetState                   = "GetState";
inline constexpr std::string_view McpGetCapabilities            = "GetCapabilities";
inline constexpr std::string_view McpGetPlotOverLineResult      = "GetPlotOverLineResult";
inline constexpr std::string_view McpSetPlotOverLinePoints     = "SetPlotOverLinePoints";
inline constexpr std::string_view McpGetPlotOverTimeResult      = "GetPlotOverTimeResult";
inline constexpr std::string_view McpSetPlotOverTimePoint       = "SetPlotOverTimePoint";
inline constexpr std::string_view McpGetScreenshot              = "GetScreenshot";
inline constexpr std::string_view McpListColorMapPresets        = "ListColorMapPresets";
inline constexpr std::string_view McpSetTransferFunctionNumber      = "SetTransferFunctionNumber";
inline constexpr std::string_view McpSetColorFunctionSynthesizer    = "SetColorFunctionSynthesizer";
inline constexpr std::string_view McpSetOpacityFunctionSynthesizer  = "SetOpacityFunctionSynthesizer";
inline constexpr std::string_view McpSetColorMapExpression          = "SetColorMapExpression";
inline constexpr std::string_view McpSetColorMapControlPoints       = "SetColorMapControlPoints";
inline constexpr std::string_view McpSetColorMapPreset          = "SetColorMapPreset";
inline constexpr std::string_view McpSetOpacityMapExpression    = "SetOpacityMapExpression";
inline constexpr std::string_view McpSetOpacityMapControlPoints = "SetOpacityMapControlPoints";
inline constexpr std::string_view McpSetTransferFunctionRange   = "SetTransferFunctionRange";
inline constexpr std::string_view McpSetTransferFunctionVariable = "SetTransferFunctionVariable";
inline constexpr std::string_view McpSetColorMapSelectorToolBar  = "SetColorMapSelectorToolBar";
inline constexpr std::string_view McpConnect                    = "Connect";
inline constexpr std::string_view McpSendChat                   = "SendChat";
inline constexpr std::string_view McpGetChatLog                 = "GetChatLog";
inline constexpr std::string_view McpAddShareView               = "AddShareView";
inline constexpr std::string_view McpGetShareList               = "GetShareList";
inline constexpr std::string_view McpApplyShareView             = "ApplyShareView";
inline constexpr std::string_view McpDisconnect                 = "Disconnect";
inline constexpr std::string_view McpSetRepetitionLevel         = "SetRepetitionLevel";
inline constexpr std::string_view McpSetAnimationImageCapture   = "SetAnimationImageCapture";
inline constexpr std::string_view McpSetAnimationInterpolation  = "SetAnimationInterpolation";
inline constexpr std::string_view McpGetAnimationKeyFrame       = "GetAnimationKeyFrame";
inline constexpr std::string_view McpDeleteAnimationKeyFrame    = "DeleteAnimationKeyFrame";
inline constexpr std::string_view McpDeleteAnimationAllKeyFrames = "DeleteAnimationAllKeyFrames";
inline constexpr std::string_view McpPlayAnimation              = "PlayAnimation";
inline constexpr std::string_view McpSaveAnimationKeyFrames     = "SaveAnimationKeyFrames";
inline constexpr std::string_view McpLoadAnimationKeyFrames     = "LoadAnimationKeyFrames";
inline constexpr std::string_view McpSetPointSize                = "SetPointSize";
inline constexpr std::string_view McpSetColorMapBar              = "SetColorMapBar";
inline constexpr std::string_view McpSetOrientationAxis          = "SetOrientationAxis";
inline constexpr std::string_view McpSetBackGroundColor          = "SetBackGroundColor";
inline constexpr std::string_view McpSetResolution               = "SetResolution";
inline constexpr std::string_view McpSetLabel                    = "SetLabel";
inline constexpr std::string_view McpSetFontColor                = "SetFontColor";
inline constexpr std::string_view McpSetShading                  = "SetShading";
inline constexpr std::string_view McpSetVolumeTransform          = "SetVolumeTransform";
inline constexpr std::string_view McpOperatePlayBackControlToolBar = "OperatePlayBackControlToolBar";
inline constexpr std::string_view McpOperateTimeStepControlToolBar = "OperateTimeStepControlToolBar";
inline constexpr std::string_view McpLoadObject                  = "LoadObject";
inline constexpr std::string_view McpDeleteObject                = "DeleteObject";
inline constexpr std::string_view McpSetDisplay                  = "SetDisplay";
inline constexpr std::string_view McpSetKeepInitial              = "SetKeepInitial";
inline constexpr std::string_view McpSetKeepFinal                = "SetKeepFinal";
inline constexpr std::string_view McpSetFocus                    = "SetFocus";
inline constexpr std::string_view McpSetObjectColor              = "SetObjectColor";
inline constexpr std::string_view McpSetObjectOpacity            = "SetObjectOpacity";
inline constexpr std::string_view McpSetObjectCoordinate         = "SetObjectCoordinate";
inline constexpr std::string_view McpSetObjectExport             = "SetObjectExport";
inline constexpr std::string_view McpSetParticleLimit            = "SetParticleLimit";
inline constexpr std::string_view McpGetEstimatedParticleNumber  = "GetEstimatedParticleNumber";
inline constexpr std::string_view Join                          = "Join";
inline constexpr std::string_view Left                          = "Left";
inline constexpr std::string_view ID                            = "ID";
inline constexpr std::string_view Operator                      = "Operator";
inline constexpr std::string_view TransferOperator              = "TransferOperator";
inline constexpr std::string_view Initialize                    = "Initialize";
inline constexpr std::string_view Chat                          = "Chat";
inline constexpr std::string_view ShareView                     = "ShareView";
inline constexpr std::string_view SharePoint                    = "SharePoint";
inline constexpr std::string_view FileList                      = "FileList";
inline constexpr std::string_view SelectedFile                  = "SelectedFile";
inline constexpr std::string_view ObjectDelete                  = "ObjectDelete";
inline constexpr std::string_view ObjectInfoParameter           = "ObjectInfoParameter";
inline constexpr std::string_view ServerSideSameTimeStepReplace = "ServerSideSameTimeStepReplace";
inline constexpr std::string_view TransferFunctionParameter     = "TransferFunctionParameter";
inline constexpr std::string_view EnsembleStatisticsParameter   = "EnsembleStatisticsParameter";
inline constexpr std::string_view RepetitionLevelParameter      = "RepetitionLevelParameter";
inline constexpr std::string_view GlyphParameter                = "GlyphParameter";
inline constexpr std::string_view PlotOverLineParameter         = "PlotOverLineParameter";
inline constexpr std::string_view PlotOverTimeParameter         = "PlotOverTimeParameter";
inline constexpr std::string_view RequestDataAt                 = "RequestDataAt";
inline constexpr std::string_view TimeStepControlParameter      = "TimeStepControlParameter";
inline constexpr std::string_view LatestTimeStep                = "LatestTimeStep";
}

namespace NetcdfStatus
{
inline constexpr std::string_view NeedsCamConnectivity = "NeedsCamConnectivity";
inline constexpr std::string_view NeedsSlacModes       = "NeedsSlacModes";
inline constexpr std::string_view ReadyVolume          = "ReadyVolume";
inline constexpr std::string_view SurfaceOnly          = "SurfaceOnly";
inline constexpr std::string_view Unsupported          = "Unsupported";
inline constexpr std::string_view Error                = "Error";
}
}
#endif // JSONKEYS_H
