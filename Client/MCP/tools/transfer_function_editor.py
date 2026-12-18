"""TransferFunctionEditorのMCPツール定義。"""
from typing import Annotated, Literal

from mcp.server.fastmcp import FastMCP
from mcp.types import ToolAnnotations
from pydantic import BaseModel, ConfigDict, Field

from transport import FileTransport


# MCP ツールが成功時にデータを返す前に値を検証するためのクラス
class ListColorMapPresetsResult(BaseModel):
    presets: list[str] = Field(min_length=1, description="カラーマップのプリセット名。Color Map Editor の Preset タブの表示順")


class TransferFunctionApplyResult(BaseModel):
    applied: bool = Field(strict=True, description="送信済みの設定が指定内容と一致しているか")
    sent_revision: Annotated[int, Field(strict=True, ge=1)] | None = Field(
        default=None, description="送信済み設定全体の版。同値 Apply では維持。サーバ受理・統計・描画の完了は含まない",
    )


class SetColorMapPresetResult(TransferFunctionApplyResult):
    applied: bool = Field(strict=True, description="サーバへ送信済みの設定で、指定した伝達関数のカラーマップが指定のプリセットと一致しているか")


class SetOpacityMapExpressionResult(TransferFunctionApplyResult):
    applied: bool = Field(strict=True, description="サーバへ送信済みの設定で、指定した伝達関数の不透明度マップが式の評価結果と一致しているか")
    min_opacity: float = Field(strict=True, ge=0, le=1, allow_inf_nan=False, description="サーバへ送信済みの不透明度マップの最小値。0 が透明、1 が不透明")
    max_opacity: float = Field(strict=True, ge=0, le=1, allow_inf_nan=False, description="サーバへ送信済みの不透明度マップの最大値。0 が透明、1 が不透明")


class OpacityControlPoint(BaseModel):
    x: float = Field(strict=True, ge=0, le=1, allow_inf_nan=False, description="値の範囲の中の位置。範囲の下端が 0、上端が 1")
    opacity: float = Field(strict=True, ge=0, le=1, allow_inf_nan=False, description="その位置の不透明度。0 が透明、1 が不透明")


class SetOpacityMapControlPointsResult(TransferFunctionApplyResult):
    applied: bool = Field(strict=True, description="サーバへ送信済みの設定で、指定した伝達関数の不透明度マップが制御点を結んだ折れ線と一致しているか")
    min_opacity: float = Field(strict=True, ge=0, le=1, allow_inf_nan=False, description="サーバへ送信済みの不透明度マップの最小値。0 が透明、1 が不透明")
    max_opacity: float = Field(strict=True, ge=0, le=1, allow_inf_nan=False, description="サーバへ送信済みの不透明度マップの最大値。0 が透明、1 が不透明")


class SetTransferFunctionRangeResult(TransferFunctionApplyResult):
    applied: bool = Field(strict=True, description="サーバへ送信済みの設定が、指定した範囲の決め方と値に一致しているか")
    mode: Literal["user", "server"] = Field(description="サーバへ送信済みの範囲の決め方。user は User Defined Min Max、server は Server Side Min Max")
    user_min: float = Field(strict=True, allow_inf_nan=False, description="サーバへ送信済みの User Defined Min Max の最小値")
    user_max: float = Field(strict=True, allow_inf_nan=False, description="サーバへ送信済みの User Defined Min Max の最大値")
    server_min: float = Field(strict=True, allow_inf_nan=False, description="Server Side Min Max の最小値。直近のデータ要求でサーバから届いたデータの最小値")
    server_max: float = Field(strict=True, allow_inf_nan=False, description="Server Side Min Max の最大値。直近のデータ要求でサーバから届いたデータの最大値")


class SetTransferFunctionVariableResult(TransferFunctionApplyResult):
    applied: bool = Field(strict=True, description="サーバへ送信済みの設定で、指定した伝達関数の変数が指定した式と一致しているか")
    variable: str = Field(strict=True, description="サーバへ送信済みの設定に入っている変数の式")


class TransferFunctionNumberResult(TransferFunctionApplyResult):
    number: int = Field(strict=True, ge=1, le=16, description="送信済みの伝達関数の総数")


class TransferFunctionSynthesizerResult(TransferFunctionApplyResult):
    expression: str = Field(strict=True, description="送信済みの合成式")


ColorExpression = Annotated[str, Field(strict=True, min_length=1, max_length=500, description="x だけを使う色成分の数式")]
ColorComponent = Annotated[float, Field(strict=True, ge=0, le=1, allow_inf_nan=False)]
RgbComponent = Annotated[int, Field(strict=True, ge=0, le=255)]
RgbSample = Annotated[list[RgbComponent], Field(min_length=3, max_length=3)]


class ColorControlPoint(BaseModel):
    model_config = ConfigDict(extra="forbid")

    x: ColorComponent = Field(description="値域の下端 0 から上端 1 までの位置")
    red: ColorComponent = Field(description="赤の強度")
    green: ColorComponent = Field(description="緑の強度")
    blue: ColorComponent = Field(description="青の強度")


class ColorMapExpressionResult(TransferFunctionApplyResult):
    start_color: RgbSample = Field(description="インデックス 0 の RGB")
    middle_color: RgbSample = Field(description="インデックス 128 の RGB")
    end_color: RgbSample = Field(description="インデックス 255 の RGB")


async def _apply(transport: FileTransport, command: str, arguments: dict) -> dict:
    """GUIでApplyを実行するMCP要求を送り、応答の結果を返す。"""
    response = await transport.request(command, arguments=arguments)
    if not response["ok"]:
        error = response["error"]
        raise RuntimeError(f"{error['code']}: {error['message']}")
    return response["result"]


# ファイル通信で使う範囲の決め方の番号（Transfer Function Editor がサーバへ送る値と同じ）
_RANGE_MODE_NUMBERS = {"user": 1, "server": 2}
_RANGE_MODE_NAMES = {number: name for name, number in _RANGE_MODE_NUMBERS.items()}


def register_tools(mcp: FastMCP, transport: FileTransport) -> None:
    """mcp に TransferFunctionEditor のツールを登録し、transport で GUI に要求を送る。"""

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True, destructiveHint=True))
    async def set_transfer_function_number(
        number: Annotated[int, Field(strict=True, ge=1, le=16, description="変更後の伝達関数の総数")],
    ) -> TransferFunctionNumberResult:
        """
        伝達関数を追加・削除する。number は Settings の Number of Transfer Functions に対応する総数で、1～16。
        各伝達関数は Color Function と Opacity Function の組で、変数、値域、マップを独立して持つ。
        例えば 2 個から number=3 にすると末尾に C3 と O3 が追加され、ほかのツールでは tf_index=2 を指定する。
        追加時は既存の設定を維持し、新しい関数は両方とも変数 q1、範囲 0～1、モード "user"。
        色はデフォルトの配色で、不透明度は 0 から 1 へ直線的に増加する。
        追加した関数を表示に使うには、必要に応じて変数、値域、マップを設定し、各 Synthesizer で関数を指定する。
        減少時は末尾から削除され、再追加しても削除した設定は復元されない。
        ユーザーが明示的に要求した場合に限って減らす。一時的に使わない関数は Synthesizer の式から外す。
        編集中の Color または Opacity Synthesizer が削除対象を参照している場合はエラー。先に合成式を変更する。
        先に connect と initialize を済ませる。Transfer Function Editor の Apply 前の変更もまとめて送信する。
        手動では Number of Transfer Functions に総数を入力し、Transfer Function Editor の Apply、jump の順に操作する。
        Apply 後の送信済み設定が指定の総数と一致すれば applied=true。同じ数の場合も true で、number は送信済みの総数。
        画面に反映するには成功後に operate_play_back_control_tool_bar を button="jump" で呼ぶ。一連の設定の最後に 1 回でよい。
        """
        result = await _apply(transport, "SetTransferFunctionNumber", {"TFNumber": number})
        return TransferFunctionNumberResult(
            applied=result["Applied"], sent_revision=result.get("SentRevision"), number=result["TFNumber"],
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_color_function_synthesizer(
        expression: Annotated[str, Field(strict=True, min_length=1, description="描画に使用する色関数の合成式")],
    ) -> TransferFunctionSynthesizerResult:
        """
        描画に使う色関数の切り替えや、複数の色関数の合成に使う。GUI の Function は編集対象、Synthesizer は描画に使う色を選ぶ。
        C1～C[N] は各伝達関数の変数、値域、マップから求めた色。N は総数で、tf_index=0 は C1。
        必要な関数がなければ、先に set_transfer_function_number で数を増やす。
        RGB の各成分を 0～1 に正規化して同じ式を適用し、結果を各成分について 0～1 に制限する。
        C2 だけなら "C2"、加算は "C1+C2"、均等な合成は "(C1+C2)/2"、7対3は "0.7*C1+0.3*C2"、乗算は "C1*C2"。
        加算では白に、乗算では黒に近づく場合がある。乗算の * は明示する。
        色を決める物理量の変更には set_transfer_function_variable を channel="color" で使う。
        色と不透明度の Synthesizer は独立しており、不透明度の切り替えには set_opacity_function_synthesizer を使う。
        構文が不正な式や存在しない色関数への参照はエラー。総数、変数、値域、マップ、不透明度はこのツールの変更対象外。
        先に connect と initialize を済ませる。Transfer Function Editor の Apply 前の変更もまとめて送信する。
        手動では Color Function の Synthesizer に式を入力し、Transfer Function Editor の Apply、jump の順に操作する。
        Apply 後の送信済み設定が指定の式と一致すれば applied=true。同じ式の場合も true で、expression は送信済みの式。
        画面に反映するには成功後に operate_play_back_control_tool_bar を button="jump" で呼ぶ。
        """
        result = await _apply(transport, "SetColorFunctionSynthesizer", {"Expression": expression})
        return TransferFunctionSynthesizerResult(
            applied=result["Applied"], sent_revision=result.get("SentRevision"), expression=result["Expression"],
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_opacity_function_synthesizer(
        expression: Annotated[str, Field(strict=True, min_length=1, description="描画に使用する不透明度関数の合成式")],
    ) -> TransferFunctionSynthesizerResult:
        """
        不透明度関数を切り替えたり合成したりして、表示する領域や透明度を調整する。
        GUI の Function は編集対象を選び、Synthesizer は描画に使う不透明度を決める。
        O1～O[N] は各伝達関数の変数、値域、マップから求めた不透明度。N は総数で、tf_index=0 は O1。
        必要な関数がなければ、先に set_transfer_function_number で数を増やす。
        0 が完全に透明、1 が完全に不透明。合成結果は 0～1 に制限される。
        O2 だけなら "O2"、加算は "O1+O2"、両方が高い領域の強調は "O1*O2"、
        高い方を採用するなら "max(O1,O2)"、半分にするなら "0.5*O1"。
        例えば O1 を高温領域で、O2 を高圧領域で不透明にすると、"O1*O2" で高温かつ高圧の領域を強調できる。
        物理量の変更には set_transfer_function_variable を channel="opacity" で使う。
        色と不透明度の Synthesizer は独立しており、色の切り替えには set_color_function_synthesizer を使う。
        構文が不正な式や存在しない不透明度関数への参照はエラー。総数、変数、値域、マップ、色はこのツールの変更対象外。
        先に connect と initialize を済ませる。Transfer Function Editor の Apply 前の変更もまとめて送信する。
        手動では Opacity Function の Synthesizer に式を入力し、Transfer Function Editor の Apply、jump の順に操作する。
        Apply 後の送信済み設定が指定の式と一致すれば applied=true。同じ式の場合も true で、expression は送信済みの式。
        画面に反映するには成功後に operate_play_back_control_tool_bar を button="jump" で呼ぶ。
        """
        result = await _apply(transport, "SetOpacityFunctionSynthesizer", {"Expression": expression})
        return TransferFunctionSynthesizerResult(
            applied=result["Applied"], sent_revision=result.get("SentRevision"), expression=result["Expression"],
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_color_map_expression(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数番号。0 が C1")],
        red_expression: ColorExpression,
        green_expression: ColorExpression,
        blue_expression: ColorExpression,
    ) -> ColorMapExpressionResult:
        """
        値に応じた色を RGB それぞれの数式で設定する。プリセットを使う場合は set_color_map_preset を使う。
        tf_index=0 は GUI の C1。式に使える変数は x だけで、色関数の値域の下端が 0、上端が 1。
        RGB の強度は 0 が最小、1 が最大。赤は (1,0,0)、緑は (0,1,0)、青は (0,0,1)、白は (1,1,1)、黒は (0,0,0)。
        x=i/255 の 256 点で評価し、各成分を 0～1 に制限してから 255 倍し、小数点以下を切り捨てる。
        数値、x、+ - * / ^ ( )、sin cos tan sqrt log exp が使える。log は自然対数。
        pi、e、abs、max、min、比較演算子は使えない。円周率は 3.14159265、絶対値は sqrt(a^2) で代用する。
        数値は .5 でなく 0.5 と書き、乗算は 2*x のように * を書く。-a^2 は (-a)^2 になるため、符号を反転するなら 0-a^2 と書く。
        ひな形（赤、緑、青の順）。黒から白は (x,x,x)、白から黒は (1-x,1-x,1-x)、青から赤は (x,0,1-x)。
        青→白→赤は (2*x,1-sqrt((2*x-1)^2),2*(1-x))、黒→赤→黄は (2*x,2*x-1,0)、赤一色は (1,0,0)。
        中央付近だけ緑にするガウス型は (0,exp(0-((x-0.5)/0.1)^2),0)。
        sqrt(x-0.5) のように 1 点でも計算できない式や構文エラーがあれば、マップは変更されない。
        この操作の変更対象は色マップ。不透明度、変数、値域の編集にはそれぞれのツールを使う。
        Apply 後の送信済み設定と全256点が一致すれば applied=true。同じ色マップの場合も true。
        start_color、middle_color、end_color は送信済みの位置 0、128、255 の色で、[R,G,B] の各成分は 0～255 の整数。
        配色が意図と異なる場合は式を直して呼び直す。
        先に connect と initialize を済ませる。Transfer Function Editor の Apply 前の変更もまとめて送信する。
        手動では対象の Color Function を選び、Edit Color Map の Expression タブに RGB の式を入力して Apply、
        Transfer Function Editor の Apply、jump の順に操作する。
        画面に反映するには成功後に operate_play_back_control_tool_bar を button="jump" で呼ぶ。
        """
        result = await _apply(transport, "SetColorMapExpression", {
            "Index": tf_index, "RedExpression": red_expression, "GreenExpression": green_expression,
            "BlueExpression": blue_expression,
        })
        return ColorMapExpressionResult(
            applied=result["Applied"], sent_revision=result.get("SentRevision"), start_color=result["StartColor"],
            middle_color=result["MiddleColor"], end_color=result["EndColor"],
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_color_map_control_points(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数番号。0 が C1")],
        points: Annotated[list[ColorControlPoint], Field(min_length=2, max_length=256, description="カラーマップの制御点")],
    ) -> TransferFunctionApplyResult:
        """
        物理量の各値に対応する色を制御点で指定する。tf_index=0 は GUI の C1。
        x は値域の下端 0 から上端 1 までの位置で、例えば値域 100～500 なら x=0.5 は 300。
        red、green、blue は 0～1。赤は (1,0,0)、緑は (0,1,0)、青は (0,0,1)、白は (1,1,1)、黒は (0,0,0)。
        2～256 個の点を指定できる。x の昇順に並べ、隣接点の各 RGB 成分を直線補間して 256 点を生成する。
        最初の点より左は最初の色、最後の点より右は最後の色になる。全体を指定するには x=0 と x=1 を含める。
        同じ x は指定できない。色を急に切り替えるなら x をわずかにずらした 2 点を使う。
        例えば低い値を青、中間を白、高い値を赤にする。プリセットを使う場合は set_color_map_preset を使う。
        各成分は補間前に 0～255 の整数に変換され、256 点の位置で補間されるため、指定色とわずかに異なる場合がある。
        この操作の変更対象は色マップ。不透明度、変数、値域の編集にはそれぞれのツールを使う。
        先に connect と initialize を済ませる。Transfer Function Editor の Apply 前の変更もまとめて送信する。
        手動では対象の Color Function を選び、Edit Color Map の Control Points タブに点数と Point、Red、Green、Blue を入力して Apply、
        Transfer Function Editor の Apply、jump の順に操作する。
        Apply 後の送信済み設定と全256点が一致すれば applied=true。同じ色マップの場合も true。
        画面に反映するには成功後に operate_play_back_control_tool_bar を button="jump" で呼ぶ。
        """
        result = await _apply(transport, "SetColorMapControlPoints", {
            "Index": tf_index,
            "ControlPoints": [{"X": point.x, "R": point.red, "G": point.green, "B": point.blue} for point in points],
        })
        return TransferFunctionApplyResult(applied=result["Applied"], sent_revision=result.get("SentRevision"))

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=True))
    async def list_color_map_presets() -> ListColorMapPresetsResult:
        """
        処理内容：Color Map Editor の Preset タブで選択できるカラーマップのプリセット名の一覧を返す。
        LLM向け説明：Transfer Function Editor の「Edit Color Map」で選べるプリセットの名前を確認するときに使う。
        名前は Preset タブの表示順に並ぶ。set_color_map_preset の name には、ここで返る名前をそのまま指定する。
        完了条件(同期)：要求に対応する成功応答を受け取り、応答にプリセット名の一覧が含まれていること。PBVR サーバへの接続やデータの登録は不要。
        R/W(副作用)：R
        """
        response = await transport.request("ListColorMapPresets")
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        return ListColorMapPresetsResult(presets=response["result"].get("ColorMapPresets"))

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_color_map_preset(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数の番号。0 が GUI の C1")],
        name: Annotated[str, Field(strict=True, min_length=1, description="list_color_map_presets が返すプリセット名")],
    ) -> SetColorMapPresetResult:
        """
        処理内容：指定した伝達関数のカラーマップをプリセットに置き換え、Transfer Function Editor の Apply を実行する。
        LLM向け説明：色の付け方を変えるときに使う。tf_index は 0 始まりで、0 が GUI の C1 に対応する。
        name には list_color_map_presets が返す名前をそのまま指定する。不透明度、変数、値の範囲は変更しない。
        rainbow のように一覧と一致しない名前で指示されたときは、list_color_map_presets で候補を確認して最も近いものを選び、選んだ名前をユーザーに伝える。
        先に connect と initialize を済ませておく。Transfer Function Editor に Apply 前の変更が残っている場合は、それらもまとめて送信される。
        手動では Color Function で C1 などを選び、Edit Color Map の Preset タブでプリセットを選んで Apply、Transfer Function Editor の Apply、jump の順に操作する。
        画面に反映するには、このツールの成功後に operate_play_back_control_tool_bar を button="jump" で呼び出す。
        完了条件(同期)：要求に対応する成功応答を受け取り、サーバへ送信済みの設定で対象のカラーマップが指定のプリセットと一致するかを applied で返す。描画の更新は待たない。
        R/W(副作用)：W
        """
        response = await transport.request("SetColorMapPreset", arguments={"Index": tf_index, "ColorMapPreset": name})
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        result = response["result"]
        return SetColorMapPresetResult(applied=result.get("Applied"), sent_revision=result.get("SentRevision"))

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_opacity_map_expression(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数の番号。0 が GUI の O1")],
        expression: Annotated[str, Field(strict=True, min_length=1, max_length=500, pattern=r"^[0-9A-Za-z+\-*/^(). ]+$", description="x の式。半角の英数字、空白、+ - * / ^ ( ) . だけを使う")],
    ) -> SetOpacityMapExpressionResult:
        """
        処理内容：指定した伝達関数の不透明度マップを式の評価結果に置き換え、Transfer Function Editor の Apply を実行する。
        LLM向け説明：どの値を濃く、どの値を薄く見せるかを式で変えるときに使う。tf_index は 0 始まりで、0 が GUI の O1 に対応する。
        式の変数は x だけで、不透明度の値の範囲の下端が 0、上端が 1 になる。x が 0 から 1 までの 256 点で式を評価し、結果を 0（透明）から 1（不透明）の範囲に丸める。
        使えるのは数値、x、+ - * / ^ ( )、関数 sin cos tan sqrt log exp だけで、log は自然対数。pi、e、abs、max、min、比較は使えない。円周率は 3.14159265 と書き、絶対値は sqrt(a^2) で代用する。
        数値は 0.5 のように書き、.5 とは書かない。先頭のマイナスは累乗より先に計算され、-a^2 は (-a)^2 になるので、負にするときは 0-a^2 と書く。
        ひな形：線形は x、逆向きは 1-x、一定は 0.3、中心 0.6・幅 0.1 のガウス型は exp(0-((x-0.6)/0.1)^2)、その高さを半分にするなら 0.5*exp(0-((x-0.6)/0.1)^2)。
        sqrt(x-0.5) のように、x の一部で値を計算できない式はエラーになる。色、変数、値の範囲は変更しない。
        応答の min_opacity と max_opacity で結果を確かめる。両方が同じなら全体が一定で、max_opacity が 0 ならこの伝達関数では何も表示されない。意図と違う場合は式を直して呼び直す。
        先に connect と initialize を済ませておく。Transfer Function Editor に Apply 前の変更が残っている場合は、それらもまとめて送信される。
        手動では Opacity Function で O1 などを選び、Edit Opacity Map の Expression タブに式を入力して Apply、Transfer Function Editor の Apply、jump の順に操作する。
        画面に反映するには、このツールの成功後に operate_play_back_control_tool_bar を button="jump" で呼び出す。
        完了条件(同期)：要求に対応する成功応答を受け取り、サーバへ送信済みの設定で対象の不透明度マップが式の評価結果と一致するかを applied で、その最小値と最大値を min_opacity と max_opacity で返す。描画の更新は待たない。
        R/W(副作用)：W
        """
        response = await transport.request("SetOpacityMapExpression", arguments={"Index": tf_index, "Expression": expression})
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        result = response["result"]
        return SetOpacityMapExpressionResult(
            applied=result.get("Applied"),
            sent_revision=result.get("SentRevision"),
            min_opacity=result.get("MinOpacity"),
            max_opacity=result.get("MaxOpacity"),
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_opacity_map_control_points(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数の番号。0 が GUI の O1")],
        points: Annotated[list[OpacityControlPoint], Field(min_length=2, max_length=256, description="折れ線の頂点（2〜256 個）。x の順に並べなくてもよい。同じ x の点は指定できない")],
    ) -> SetOpacityMapControlPointsResult:
        """
        処理内容：指定した伝達関数の不透明度マップを、制御点を結んだ折れ線に置き換え、Transfer Function Editor の Apply を実行する。
        LLM向け説明：どの値を濃く、どの値を薄く見せるかを、折れ線の頂点で指定するときに使う。tf_index は 0 始まりで、0 が GUI の O1 に対応する。
        各点の x は不透明度の値の範囲の中の位置で、範囲の下端が 0、上端が 1。opacity は 0（透明）から 1（不透明）。点は x の順に直線で結ばれ、256 点の不透明度マップになる。
        最初の点より左は最初の点の opacity、最後の点より右は最後の点の opacity になる。全体の形を決めるには x=0 と x=1 の点を入れる。
        同じ x の点は指定できない。ある値を境に急に変える段差は、x をわずかにずらした 2 点で表す。例えば 0.5 より上だけ見せるなら (0, 0)、(0.5, 0)、(0.504, 1)、(1, 1)。
        台形、三角形、特定の値の帯だけを見せる形に向く。なめらかな山形や曲線は set_opacity_map_expression を使う。
        ひな形：低い値を消すなら (0, 0)、(0.12, 0)、(0.15, 0.5)、(1, 0.5)。中央が最大の三角形なら (0, 0)、(0.5, 1)、(1, 0)。
        応答の min_opacity と max_opacity で結果を確かめる。256 点の位置で単精度の値にするので、指定した値からわずかにずれることがある（上の三角形の max_opacity は約 0.996）。
        max_opacity が 0 ならこの伝達関数では何も表示されない。意図と違う場合は点を直して呼び直す。色、変数、値の範囲は変更しない。
        先に connect と initialize を済ませておく。Transfer Function Editor に Apply 前の変更が残っている場合は、それらもまとめて送信される。
        手動では Opacity Function で O1 などを選び、Edit Opacity Map の Control Points タブで点数と各点の Points、Opacity を入力して Apply、Transfer Function Editor の Apply、jump の順に操作する。
        画面に反映するには、このツールの成功後に operate_play_back_control_tool_bar を button="jump" で呼び出す。
        完了条件(同期)：要求に対応する成功応答を受け取り、サーバへ送信済みの設定で対象の不透明度マップが制御点を結んだ折れ線と一致するかを applied で、その最小値と最大値を min_opacity と max_opacity で返す。描画の更新は待たない。
        R/W(副作用)：W
        """
        positions = [point.x for point in points]
        if len(set(positions)) != len(positions):
            raise ValueError("Two control points cannot have the same x. For a step, use two points whose x differ slightly, such as 0.5 and 0.504.")

        response = await transport.request(
            "SetOpacityMapControlPoints",
            arguments={"Index": tf_index, "ControlPoints": [[point.x, point.opacity] for point in points]},
        )
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        result = response["result"]
        return SetOpacityMapControlPointsResult(
            applied=result.get("Applied"),
            sent_revision=result.get("SentRevision"),
            min_opacity=result.get("MinOpacity"),
            max_opacity=result.get("MaxOpacity"),
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_transfer_function_range(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数の番号。0 が GUI の C1 と O1")],
        channel: Annotated[Literal["color", "opacity"], Field(description="color は Color Function（C1 など）の範囲、opacity は Opacity Function（O1 など）の範囲")],
        mode: Annotated[Literal["user", "server"], Field(description="user は range_min から range_max までを範囲にする。server はサーバがデータから求めた最小・最大を範囲にする")],
        range_min: Annotated[float | None, Field(strict=True, ge=-1e17, le=1e17, allow_inf_nan=False, description="mode が user のときの範囲の下端。実データの値")] = None,
        range_max: Annotated[float | None, Field(strict=True, ge=-1e17, le=1e17, allow_inf_nan=False, description="mode が user のときの範囲の上端。range_min より大きい実データの値")] = None,
    ) -> SetTransferFunctionRangeResult:
        """
        処理内容：指定した伝達関数の色または不透明度について、値の範囲の決め方と最小・最大を設定し、Transfer Function Editor の Apply を実行する。
        LLM向け説明：色や不透明度を割り当てる値の範囲を変えるときに使う。範囲の下端がカラーマップや不透明度マップの左端、上端が右端に対応し、範囲の外の値は端の色や不透明度になる。
        色（channel="color"）と不透明度（channel="opacity"）は別々の範囲を持つ。色か不透明度かを指定せずに範囲を指示されたときは、このツールを2回呼んで両方に同じ範囲を設定し、両方に設定したことをユーザーに伝える。
        mode="user" は range_min から range_max までを範囲にする。どちらも実データの値で、小数第8位に丸められる。range_min は range_max より小さくする。
        mode="server" はサーバがデータから求めた最小・最大を範囲にする。このとき range_min と range_max は指定しない。
        応答の server_min と server_max は、直近のデータ要求でサーバから届いたデータの最小・最大で、範囲を決める目安になる。jump の前は実際のデータと合っていないことがある。
        tf_index は 0 始まりで、0 が GUI の C1 と O1 に対応する。カラーマップ、不透明度マップ、変数は変更しない。
        先に connect と initialize を済ませておく。Transfer Function Editor に Apply 前の変更が残っている場合は、それらもまとめて送信される。
        手動では Color Function または Opacity Function で C1 や O1 を選び、User Defined Min Max か Server Side Min Max を選んで値を入力し、Transfer Function Editor の Apply、jump の順に操作する。
        画面に反映するには、このツールの成功後に operate_play_back_control_tool_bar を button="jump" で呼び出す。
        完了条件(同期)：要求に対応する成功応答を受け取り、サーバへ送信済みの設定が指定した内容と一致するかを applied で、送信済みの範囲の決め方と値を mode、user_min、user_max で、サーバから届いた最小・最大を server_min、server_max で返す。描画の更新は待たない。
        R/W(副作用)：W
        """
        if mode == "user":
            if range_min is None or range_max is None:
                raise ValueError("range_min and range_max are required when mode is user.")
            if not range_min < range_max:
                raise ValueError("range_min must be less than range_max.")
        elif range_min is not None or range_max is not None:
            raise ValueError("range_min and range_max must be omitted when mode is server.")

        prefix = "Color" if channel == "color" else "Opacity"
        arguments = {"Index": tf_index, f"{prefix}RangeMode": _RANGE_MODE_NUMBERS[mode]}
        if mode == "user":
            arguments[f"{prefix}UserRangeMin"] = range_min
            arguments[f"{prefix}UserRangeMax"] = range_max
        response = await transport.request("SetTransferFunctionRange", arguments=arguments)
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        result = response["result"]
        return SetTransferFunctionRangeResult(
            applied=result.get("Applied"),
            sent_revision=result.get("SentRevision"),
            mode=_RANGE_MODE_NAMES.get(result.get(f"{prefix}RangeMode")),
            user_min=result.get(f"{prefix}UserRangeMin"),
            user_max=result.get(f"{prefix}UserRangeMax"),
            server_min=result.get(f"{prefix}ServerRangeMin"),
            server_max=result.get(f"{prefix}ServerRangeMax"),
        )

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=False, idempotentHint=True))
    async def set_transfer_function_variable(
        tf_index: Annotated[int, Field(strict=True, ge=0, le=15, description="0 始まりの伝達関数の番号。0 が GUI の C1 と O1")],
        channel: Annotated[Literal["color", "opacity"], Field(description="color は Color Function（C1 など）の変数、opacity は Opacity Function（O1 など）の変数")],
        variable: Annotated[str, Field(strict=True, min_length=1, max_length=500, pattern=r"^[0-9A-Za-z+\-*/^(),. ]+$", description="色や不透明度を決める量の式。半角の英数字、演算子、括弧、カンマ、小数点で書き、名前と関数は小文字にする。例 q1、z、sqrt(q1^2+q2^2+q3^2)")],
    ) -> SetTransferFunctionVariableResult:
        """
        処理内容：指定した伝達関数の色または不透明度の変数（色や不透明度を決める量の式）を設定し、Transfer Function Editor の Apply を実行する。
        LLM向け説明：色や不透明度を、データのどの量で決めるかを変えるときに使う。別の成分、座標、勾配、複数の成分を組み合わせた量を式で指定できる。
        色（channel="color"）と不透明度（channel="opacity"）は別々の変数を持つ。色か不透明度かを指定せずに変数を指示されたときは、このツールを2回呼んで両方に同じ式を設定し、両方に設定したことをユーザーに伝える。
        式に書ける名前は、データの成分 q1、q2、…（データの成分数まで）、座標 x、y、z、勾配 dq1x、dq1y、dq1z（q1 の x、y、z 方向の勾配。q2 以降も同じ）。名前と関数は小文字で書く。
        演算子は + - * / ^ と括弧。関数は sqrt、cbrt、log（自然対数）、log10、exp、abs、floor、ceil、sin、cos、tan、asin、acos、atan、sinh、cosh、tanh、asinh、acosh、atanh、
        heavi(v)（v が 0 より大きければ 1、それ以外は 0）、rect(v)（v の絶対値が 0.5 以下なら 1、それ以外は 0）、min(a,b)、max(a,b)、gauss(v,s)（exp(-v^2/(2*s))）、sigmoid(v,a)（1/(1+exp(a*v))）。
        例：ベクトルの大きさは sqrt(q1^2+q2^2+q3^2)、勾配の大きさは sqrt(dq1x^2+dq1y^2+dq1z^2)、対数は log10(q1)、高さで色分けするなら z。
        マイナスの符号は式の先頭と "(" の直後にだけ書ける。それ以外は q1*(-1) や max(q1,(-1)*q2) のように括弧を使う。小数は 0.5 のように書く（.5 は不可）。累乗を続けると左から計算される（2^3^2 は 64）。
        サーバは式を検査しないので、送る前に PBVR が書き方とデータの成分数を確かめ、誤りがあれば理由を返す。0 以下の値の log、負の値の sqrt、0 での割り算のように、データによって値を計算できない点が出る式は避ける。
        変数を変えたら、値の範囲もその量に合わせる。続けて set_transfer_function_range を mode="server" で呼ぶと、次の jump でサーバが新しい変数の最小・最大を求めて範囲にする。範囲を数値で決めるなら mode="user" を使う。
        応答の variable には、サーバへ送信済みの設定に入っている式が入る。設定した式をユーザーに伝える。
        tf_index は 0 始まりで、0 が GUI の C1 と O1 に対応する。カラーマップ、不透明度マップ、値の範囲は変更しない。
        先に connect と initialize を済ませておく。Transfer Function Editor に Apply 前の変更が残っている場合は、それらもまとめて送信される。
        手動では Color Function または Opacity Function の Function で C1 や O1 を選び、「= f( )」の欄に式を入力して、Transfer Function Editor の Apply、jump の順に操作する。
        画面に反映するには、このツールの成功後に operate_play_back_control_tool_bar を button="jump" で呼び出す。
        完了条件(同期)：要求に対応する成功応答を受け取り、サーバへ送信済みの設定の変数が指定した式と一致するかを applied で、送信済みの変数の式を variable で返す。描画の更新は待たない。
        R/W(副作用)：W
        """
        key = "ColorVariable" if channel == "color" else "OpacityVariable"
        response = await transport.request("SetTransferFunctionVariable", arguments={"Index": tf_index, key: variable})
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        result = response["result"]
        return SetTransferFunctionVariableResult(
            applied=result.get("Applied"), sent_revision=result.get("SentRevision"), variable=result.get(key),
        )


# MCPツールの記入例。
# 公開名、説明、型・制約、ファイル通信のコマンド名とキーを実際の仕様に置き換える。
#
# すでに register_tools がある場合は、ツール定義を既存の関数内に追加する。
#
# from typing import Annotated
#
# from mcp.server.fastmcp import FastMCP
# from pydantic import BaseModel, Field
#
# from transport import FileTransport
#
# 値の型と制約をまとめた定義
# ExampleValue = Annotated[int, Field(strict=True, ge=1, le=100, description="設定値")]
#
# MCP ツールが成功時にデータを返す前に値を検証するためのクラス
# class SetExampleValueResult(BaseModel):
#     example_value: ExampleValue = Field(description="適用後の値") # メンバ変数
#
# def register_tools(mcp: FastMCP, transport: FileTransport) -> None:
#     """MCPツールを共有のサーバーと通信経路に登録する。"""
#     @mcp.tool()
#     async def set_example_value(example_value: ExampleValue) -> SetExampleValueResult:
#         """
#         処理内容：
#         LLM向け説明：
#         完了条件(同期)：
#         R/W(副作用)：
#         """
#
#         # SetExampleValue:コマンド名、command.txtに記述されるもの
#         # arguments:引数の辞書
#         # ExampleValue:辞書のキー
#         # example_value:辞書の値
#         response = await transport.request("SetExampleValue", arguments={"ExampleValue": example_value})
#
#         if not response["ok"]:
#             error = response["error"]
#             raise RuntimeError(f"{error['code']}: {error['message']}")
#
#         return SetExampleValueResult(example_value=response["result"].get("ExampleValue"))
