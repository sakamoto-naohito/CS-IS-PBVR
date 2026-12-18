"""MCPツールの入出力をファイル通信のキーに対応づける。"""

from transport import FileTransport


# 変換対象のキーを応答内の位置ごとに指定する。タプルの第2項は子要素のキー対応表。
_FPS = {"ShowFps": "show_fps", "ShowTimeStep": "show_time_step"}
_IMAGE_CAPTURE = {"ImageCapture": "image_capture", "ImageFileName": "image_file_name"}
_FRAME_COUNT = {"TotalKeyFrames": "total_key_frames"}
_SHADING = {
    "ShadingType": "shading_type",
    "Ambient": "ambient",
    "Diffuse": "diffuse",
    "Specular": "specular",
    "Shininess": "shininess",
}
_COLOR_MAP_BAR = {"Display": "display", "Caption": "caption", "OrientationType": "orientation_type"}
_ORIENTATION_AXIS = {"Display": "display", "AxisType": "axis_type", "BoxType": "box_type"}
_RESOLUTION = {"Width": "width", "Height": "height"}
_COLOR_MAP_SELECTION = {"SelectedLabel": "selected_label", "SelectedIndex": "selected_index"}
_GLYPH = {
    "Type": "type",
    "ScaleFactor": "scale_factor",
    "Direction1": "direction1",
    "Direction2": "direction2",
    "Direction3": "direction3",
    "SizeMode": "size_mode",
    "SizeVariables": "size_variables",
    "DistributionMode": "distribution_mode",
    "NumberOfSamplePoints": "number_of_sample_points",
    "Seed": "seed",
    "Stride": "stride",
    "ColorMap": "color_map",
    "ColorMapRgb": "color_map_rgb",
    "ColorMode": "color_mode",
    "ColorVariables": "color_variables",
    "HasUnappliedChanges": "has_unapplied_changes",
}
_PLOT_POINT = {"Translation": "translation", "Coords": "coords"}
_PLOT_LINE_SETTINGS = {
    "Enabled": "enabled",
    "Resolution": "resolution",
    "Variable": "variable",
    "HasUnappliedChanges": "has_unapplied_changes",
    "StartPoint": ("start_point", _PLOT_POINT),
    "EndPoint": ("end_point", _PLOT_POINT),
}
_TRANSFER_FUNCTION_CHANNEL = {
    "Name": "name",
    "Variable": "variable",
    "Map": "map",
    "Histogram": "histogram",
    "Range": ("range", {
        "Mode": "mode",
        "UserMin": "user_min",
        "UserMax": "user_max",
        "ServerMin": "server_min",
        "ServerMax": "server_max",
    }),
}
_COLOR = {"Color": "color"}
_PARTICLE_SOURCE = {
    "DataRequestId": "data_request_id",
    "SentRevision": "sent_revision",
    "TimeStep": "time_step",
    "VolumeUuid": "volume_uuid",
}

_STATE = {
    "UserID": "user_id",
    "LoggedInUserIDs": "logged_in_user_ids",
    "OperatorID": "operator_id",
    "BackgroundColor": "background_color",
    "FontColor": "font_color",
    "viewport": ("viewport", _RESOLUTION),
    "Glyph": ("glyph", _GLYPH),
    "Connection": ("connection", {
        "Connected": "connected",
        "Initialized": "initialized",
        "InitializationPending": "initialization_pending",
        "Host": "host",
        "Port": "port",
        "Initialization": ("initialization", {
            "Mode": "mode",
            "SamplingType": "sampling_type",
            "VolumeDataFilePath": "volume_data_file_path",
            "TransferFunctionFilePath": "transfer_function_file_path",
        }),
    }),
    "PlotOverLine": ("plot_over_line", _PLOT_LINE_SETTINGS),
    "PlotOverTime": ("plot_over_time", {
        "Enabled": "enabled",
        "Variable": "variable",
        "Translation": "translation",
        "Coords": "coords",
    }),
    "PlayBackControl": ("play_back_control", {
        "Play": "play",
        "Reverse": "reverse",
        "KeepLast": "keep_last",
        "Loop": "loop",
        "DataRequestPending": "data_request_pending",
    }),
    "Shading": ("shading", _SHADING),
    "AnimationControl": ("animation_control", {
        "ImageCapture": "image_capture",
        "ImageFileName": "image_file_name",
        "Interpolation": "interpolation",
        "TotalKeyFrames": "total_key_frames",
        "TotalAnimationFrames": "total_animation_frames",
    }),
    "ColorMapSelector": ("color_map_selector", _COLOR_MAP_SELECTION),
    "ColorMapBar": ("color_map_bar", _COLOR_MAP_BAR),
    "OrientationAxis": ("orientation_axis", _ORIENTATION_AXIS),
    "Labels": ("labels", _FPS),
    "DisplayedFrame": ("displayed_frame", {"FrameId": "frame_id", **_PARTICLE_SOURCE}),
    "TransferFunctionEditor": ("transfer_function_editor", {
        "SentRevision": "sent_revision",
        "StatisticsSource": ("statistics_source", _PARTICLE_SOURCE),
        "Number": "number",
        "ColorFunctionSynthesizer": "color_function_synthesizer",
        "OpacityFunctionSynthesizer": "opacity_function_synthesizer",
        "TransferFunctions": ("transfer_functions", {
            "TFIndex": "tf_index",
            "Color": ("color", _TRANSFER_FUNCTION_CHANNEL),
            "Opacity": ("opacity", _TRANSFER_FUNCTION_CHANNEL),
        }),
    }),
}

_RESULT_FIELDS = {
    "GetState": _STATE,
    "GetCapabilities": {
        "SupportedCommands": "supported_commands",
        "Features": ("features", {
            "IncludeMaps": "include_maps",
            "IncludeHistograms": "include_histograms",
            "UseTransferFunctionFile": "use_transfer_function_file",
            "TransferFunctionTracking": "transfer_function_tracking",
        }),
    },
    "SetGlyphParameter": {"Glyph": ("glyph", _GLYPH)},
    "GetPlotOverLineResult": {
        "HasResult": "has_result",
        "TimeStep": "time_step",
        "XAxis": "x_axis",
        "ValueOnLine": "value_on_line",
    },
    "SetPlotOverLinePoints": _PLOT_LINE_SETTINGS,
    "GetPlotOverTimeResult": {
        "RequestedCount": "requested_count",
        "ReturnedCount": "returned_count",
        "Samples": ("samples", {"TimeStep": "time_step", "Values": "values"}),
    },
    "SetPlotOverTimePoint": {"Enabled": "enabled", "Coords": "coords"},
    "SetAnimationImageCapture": _IMAGE_CAPTURE,
    "SetAnimationInterpolation": {"Interpolation": "interpolation"},
    "GetAnimationKeyFrame": _FRAME_COUNT,
    "DeleteAnimationKeyFrame": _FRAME_COUNT,
    "DeleteAnimationAllKeyFrames": _FRAME_COUNT,
    "PlayAnimation": {"Playing": "playing", "TotalKeyFrames": "total_key_frames"},
    "SaveAnimationKeyFrames": {"FilePath": "file_path"},
    "LoadAnimationKeyFrames": {
        "TotalKeyFrames": "total_key_frames",
        "TotalAnimationFrames": "total_animation_frames",
    },
    "SetColorMapBar": _COLOR_MAP_BAR,
    "SetOrientationAxis": _ORIENTATION_AXIS,
    "SetBackGroundColor": _COLOR,
    "SetResolution": _RESOLUTION,
    "SetLabel": _FPS,
    "SetFontColor": _COLOR,
    "SetShading": _SHADING,
    "SetColorMapSelectorToolBar": _COLOR_MAP_SELECTION,
    "GetEstimatedParticleNumber": {"EstimatedParticleNumber": "estimated_particle_number"},
}

_FILE_PATH_ARGUMENT = {"file_path": "FilePath"}
_ARGUMENT_FIELDS = {
    "SetAnimationImageCapture": {"image_capture": "ImageCapture", "image_file_name": "ImageFileName"},
    "SetAnimationInterpolation": {"interpolation": "Interpolation"},
    "SaveAnimationKeyFrames": _FILE_PATH_ARGUMENT,
    "LoadAnimationKeyFrames": _FILE_PATH_ARGUMENT,
    "SetShading": {
        "shading_type": "ShadingType",
        "ambient": "Ambient",
        "diffuse": "Diffuse",
        "specular": "Specular",
        "shininess": "Shininess",
    },
}


def _tool_result(value, fields: dict):
    """応答の指定されたキーを戻す。fields はファイル通信キーから公開キーへの対応表。"""
    if isinstance(value, list):
        return [_tool_result(item, fields) for item in value]
    if not isinstance(value, dict):
        return value

    result = {}
    for key, item in value.items():
        field = fields.get(key, key)
        if isinstance(field, tuple):
            tool_key, children = field
            result[tool_key] = _tool_result(item, children)
        else:
            result[field] = item
    return result


class ToolTransport(FileTransport):
    """公開ツールとファイル通信の間で対象の引数および応答キーを変換する。"""

    async def request(self, command: str, arguments: dict | None = None) -> dict:
        """command と arguments からファイル要求を送り、公開ツール向けの応答を返す。"""
        argument_fields = _ARGUMENT_FIELDS.get(command)
        if arguments is not None and argument_fields is not None:
            arguments = {argument_fields.get(key, key): value for key, value in arguments.items()}

        response = await super().request(command, arguments)
        result_fields = _RESULT_FIELDS.get(command)
        if response["ok"] and result_fields is not None:
            response["result"] = _tool_result(response["result"], result_fields)
        if command == "GetState":
            # ファイル通信の版とは独立して、get_state の公開応答は従来の版を返す。
            response["version"] = 1
        return response
