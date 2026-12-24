"""lab.html の掲載例を確かめ、111〜120 の Markdown 用 GIF を作る。"""

import argparse
import base64
from pathlib import Path
import subprocess
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parent


def render(page, no, check_only):
    page.goto((root / "lab.html").as_uri() + "#" + str(no))
    page.wait_for_function("id => row.id === id", arg=str(no))
    page.evaluate("() => document.fonts.ready")
    steps = page.evaluate("""()=>{
        for(const sample of row.samples) {
            for(const [field,score] of [['output','score'],['altOutput','alt']]){
                const v=evaluate(row.id,sample.input,sample[field]);
                if(v.value!==v.claimed||v.value!==sample[score]) throw Error(row.id+' score');
            }
        }
        return frames.length
    }""")
    if check_only:
        print(no, steps, "frames OK")
        return
    # 各状態に同じ時間を割り当て、先頭と末尾で少し止める。
    fps = max(2, round(steps / 7))
    dest = root / str(no) / "replay.gif"
    vf = "[0:v]scale=800:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=160[p];[b][p]paletteuse=dither=none:diff_mode=rectangle"
    cmd = [
        "ffmpeg",
        "-v",
        "error",
        "-y",
        "-f",
        "image2pipe",
        "-framerate",
        str(fps),
        "-i",
        "pipe:0",
        "-filter_complex",
        vf,
        "-loop",
        "0",
        str(dest),
    ]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        for t in range(steps):
            frame = page.evaluate(
                """t=>{
                draw(t);
                return $('screen').toDataURL().split(',')[1]
            }""",
                t,
            )
            hold = fps if t == 0 else 2 * fps if t == steps - 1 else 1
            proc.stdin.write(base64.b64decode(frame) * hold)
    if proc.returncode:
        raise RuntimeError(no)
    print(no, steps, dest.stat().st_size, "bytes", flush=True)


def main():
    arg = argparse.ArgumentParser(description=__doc__)
    arg.add_argument(
        "--check", action="store_true", help="GIF を書き換えず採点だけ確認"
    )
    arg.add_argument("--chromium", help="インストール済みの Chromium を指定")
    args = arg.parse_args()
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=args.chromium)
        page = browser.new_page()
        for i in range(111, 121):
            render(page, i, args.check)
        browser.close()


if __name__ == "__main__":
    main()
