"""Check Epic's local editor bridge. Pass --play only on the empty Entry map."""
import argparse
import asyncio
import json

from mcp import ClientSession
from mcp.client.streamable_http import streamable_http_client


async def verify(play):
    async with streamable_http_client("http://127.0.0.1:19858/mcp") as (reader, writer, _):
        async with ClientSession(reader, writer) as session:
            await session.initialize()

            async def editor(method, **arguments):
                result = await session.call_tool("call_tool", {
                    "toolset_name": "EditorToolset.EditorAppToolset",
                    "tool_name": method,
                    "arguments": arguments,
                })
                if result.isError:
                    raise RuntimeError(result.content[0].text)
                return json.loads(result.content[0].text)["returnValue"]

            running = await editor("IsPIERunning")
            print(f"Play In Editor running: {running}")
            if not play:
                return
            if running is not False:
                raise RuntimeError("Leave the existing play session untouched.")
            await editor("StartPIE", options={"bSimulate": False, "playMode": "PlayMode_InViewPort"})
            try:
                if await editor("IsPIERunning") is not True:
                    raise RuntimeError("Play did not start")
            finally:
                await editor("StopPIE")
            if await editor("IsPIERunning") is not False:
                raise RuntimeError("Play did not stop")
            print("PASS: started and stopped Play In Editor")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--play", action="store_true", help="Start and stop the current level")
    asyncio.run(verify(parser.parse_args().play))
