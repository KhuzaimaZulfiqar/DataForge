#!/usr/bin/env python3
"""
DataForge Optional Extension: OCR Report Bridge (ocr_bridge.py)
---------------------------------------------------------------
Converts scanned reports (images/PDFs via offline Tesseract CLI, or raw OCR
text files) into structured CSV files ready for DataForge C++ cleaning.

Security Best Practice:
  - NEVER hardcode API keys in source code.
  - Optional cloud OCR keys are loaded exclusively from environment variables
    or a git-ignored local `.env` file (see `.env.example`).
  - Secrets are always redacted before any diagnostic output.
"""

import argparse
import csv
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Dict, List


def load_dotenv_file(env_path: Path) -> Dict[str, str]:
    """Minimal zero-dependency .env loader (does not overwrite existing env vars)."""
    loaded: Dict[str, str] = {}
    if not env_path.exists():
        return loaded
    for raw_line in env_path.read_text(encoding="utf-8").splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, val = line.split("=", 1)
        key = key.strip()
        val = val.strip().strip('"').strip("'")
        if key and key not in os.environ:
            os.environ[key] = val
            loaded[key] = val
    return loaded


def mask_secret(secret: str) -> str:
    """Safely redact secrets so keys are never leaked to stdout/logs."""
    if not secret:
        return "<not-set>"
    if len(secret) <= 6:
        return "******"
    return f"{secret[:3]}...{secret[-3:]}"


def run_tesseract_ocr(image_path: Path, tesseract_cmd: str) -> str:
    """Invoke local offline Tesseract CLI to extract raw text from an image."""
    if not shutil.which(tesseract_cmd):
        raise FileNotFoundError(
            f"Tesseract executable '{tesseract_cmd}' was not found on PATH. "
            "Install Tesseract OCR or use `--from-text <file.txt>` for offline testing."
        )
    proc = subprocess.run(
        [tesseract_cmd, str(image_path), "stdout", "--psm", "6"],
        capture_output=True,
        text=True,
        check=False,
    )
    if proc.returncode != 0:
        raise RuntimeError(f"Tesseract failed: {proc.stderr.strip()}")
    return proc.stdout


def parse_ocr_text_to_rows(raw_text: str) -> List[List[str]]:
    """
    Convert whitespace/pipe/tab-separated OCR lines into normalized CSV rows.
    Handles common OCR artifacts like extra spaces, pipes, and currency symbols.
    """
    rows: List[List[str]] = []
    for line in raw_text.splitlines():
        cleaned = line.strip()
        if not cleaned or set(cleaned) <= {"-", "=", "_", "|", " "}:
            continue
        if "|" in cleaned:
            parts = [p.strip() for p in cleaned.split("|") if p.strip()]
        elif "\t" in cleaned:
            parts = [p.strip() for p in cleaned.split("\t") if p.strip()]
        elif "," in cleaned:
            parts = [p.strip() for p in cleaned.split(",")]
        else:
            parts = [p.strip() for p in re.split(r"\s{2,}", cleaned) if p.strip()]
            if len(parts) == 1:
                parts = cleaned.split()
        if parts:
            rows.append(parts)
    return rows


def write_csv(rows: List[List[str]], output_csv: Path) -> int:
    """Normalize column widths and write clean RFC-4180 CSV."""
    if not rows:
        raise ValueError("No tabular rows could be extracted from input.")
    max_cols = max(len(r) for r in rows)
    output_csv.parent.mkdir(parents=True, exist_ok=True)
    with output_csv.open("w", newline="", encoding="utf-8") as fh:
        writer = csv.writer(fh)
        for row in rows:
            padded = row + [""] * (max_cols - len(row))
            writer.writerow(padded)
    return len(rows)


def main() -> int:
    project_root = Path(__file__).resolve().parent.parent
    load_dotenv_file(project_root / ".env")

    parser = argparse.ArgumentParser(
        description="DataForge OCR Report Bridge: Convert scanned reports into CSV."
    )
    parser.add_argument("input_file", nargs="?", help="Path to scanned image or raw OCR text file")
    parser.add_argument("-o", "--output", default="exports/ocr_extracted.csv", help="Output CSV path")
    parser.add_argument("--from-text", action="store_true", help="Parse an existing raw OCR text file")
    parser.add_argument("--check-config", action="store_true", help="Verify environment config safely (keys masked)")
    args = parser.parse_args()

    tesseract_cmd = os.environ.get("TESSERACT_CMD", "tesseract")
    api_provider = os.environ.get("OCR_API_PROVIDER", "none")
    api_key = os.environ.get("OCR_API_KEY", "")

    if args.check_config:
        print("[DataForge OCR Bridge - Secure Config Check]")
        print(f"  TESSERACT_CMD    : {tesseract_cmd} (installed={bool(shutil.which(tesseract_cmd))})")
        print(f"  OCR_API_PROVIDER : {api_provider}")
        print(f"  OCR_API_KEY      : {mask_secret(api_key)}")
        return 0

    if not args.input_file:
        parser.error("Provide an input_file or use --check-config.")

    in_path = Path(args.input_file)
    if not in_path.exists():
        print(f"[ERROR] Input file not found: {in_path}", file=sys.stderr)
        return 1

    try:
        if args.from_text or in_path.suffix.lower() in {".txt", ".ocr", ".tsv"}:
            raw_text = in_path.read_text(encoding="utf-8")
        else:
            raw_text = run_tesseract_ocr(in_path, tesseract_cmd)

        rows = parse_ocr_text_to_rows(raw_text)
        out_path = Path(args.output)
        count = write_csv(rows, out_path)
        print(f"[OK] Extracted {count} rows -> {out_path}")
        print("Next step: Load this CSV in DataForge C++ and run Data Doctor / AutoFix!")
        return 0
    except Exception as exc:
        print(f"[ERROR] {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())

