"""TotalParticlesToolBarのMCPツール定義。"""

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

from mcp.server.fastmcp import FastMCP
from mcp.types import ToolAnnotations
from pydantic import BaseModel, Field

from transport import FileTransport


class EstimatedParticleNumberResult(BaseModel):
    """CS の推定粒子数を符号付き64ビットの範囲で返す。"""

    estimated_particle_number: int = Field(strict=True, ge=0, le=2**63 - 1)


def register_tools(mcp: FastMCP, transport: FileTransport) -> None:
    """推定粒子数の取得ツールを登録する。"""

    @mcp.tool(annotations=ToolAnnotations(readOnlyHint=True))
    async def get_estimated_particle_number() -> EstimatedParticleNumberResult:
        """CS専用。現在のステップの粒子数を、適用済み設定とヒストグラムから概算する。

        不透明度マップや Particle Limit を変更して Apply した後に使う。
        既定の目安は100万粒子程度。1000万粒子程度では処理が重くなり、
        1億粒子程度ではサーバまたはクライアントがクラッシュし得る。
        異なる変数式の分布の独立性を仮定するため、誤差が大きくなることがある。
        Particle Limit を超える推定も返す。Repetition Level を変更しても推定値は変化しない。
        要求に対応する成功応答を待って粒子数を返す。読み取り専用。
        """
        response = await transport.request("GetEstimatedParticleNumber")
        if not response["ok"]:
            error = response["error"]
            raise RuntimeError(f"{error['code']}: {error['message']}")
        return EstimatedParticleNumberResult.model_validate(response["result"])
