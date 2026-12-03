"""Convert the desktop MP3s to unsigned 8-bit, 16 kHz mono PCM for the CYD."""

from pathlib import Path
import shutil
import subprocess


def main():
    project = Path(__file__).resolve().parent
    destination = project / "audio"
    destination.mkdir(exist_ok=True)
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        from imageio_ffmpeg import get_ffmpeg_exe

        ffmpeg = get_ffmpeg_exe()

    for name, source in {
        "green": "computer_work_beep.mp3",
        "yellow": "alert16.mp3",
        "red": "voy_redalert.mp3",
        "destruct": "autodestructsequencearmed_ep.mp3",
    }.items():
        subprocess.run(
            [ffmpeg, "-nostdin", "-v", "error", "-y",
             "-i", str(project.parent / "Assets" / source),
             "-ac", "1", "-ar", "16000", "-af", "volume=0.65",
             "-f", "u8", str(destination / f"{name}.pcm")],
            check=True,
        )


if __name__ == "__main__":
    main()
