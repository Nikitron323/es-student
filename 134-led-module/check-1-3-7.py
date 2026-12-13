import re
import time
from datetime import datetime
from pathlib import Path

import serial
from serial.tools import list_ports

VID = 0x2E8A
PID = 0x000A
PROJECT = "134-led-module"
LOG_PATH = Path(__file__).with_name("device-1-3-7.log")
PASSPORT_KEYS = ("project", "repo", "board", "serial", "chip")


def read_passport(device):
    answers = []
    with serial.Serial(device, timeout=0.2, write_timeout=1) as port:
        time.sleep(0.2)
        port.reset_input_buffer()
        started = time.monotonic()
        port.write(b"i")
        pending = bytearray()
        while time.monotonic() - started < 2:
            pending.extend(port.readline())
            if pending.endswith(b"\n"):
                line = pending.decode("ascii", errors="replace").strip()
                if line:
                    answers.append((time.monotonic() - started, line))
                pending.clear()
    if pending.strip():
        raise ValueError("Последняя строка паспорта получена не полностью.")
    return answers


def validate_passport(answers, usb_serial):
    fields = [line.partition(": ") for _, line in answers]
    if tuple(key for key, _, _ in fields) != PASSPORT_KEYS or any(
        not separator or not value for _, separator, value in fields
    ):
        raise ValueError("Ожидались пять строк паспорта в установленном порядке.")

    values = {key: value for key, _, value in fields}
    if values["project"] != PROJECT:
        raise ValueError("Плата сообщила имя другого проекта.")
    if not usb_serial or values["serial"].casefold() != usb_serial.casefold():
        raise ValueError("Серийный номер паспорта не совпал с номером USB.")
    if not re.fullmatch(
        r"manufacturer 0x[0-9a-f]{3}, part 0x[0-9a-f]{4}, revision \d+",
        values["chip"],
    ):
        raise ValueError("Строка chip имеет неверный формат.")


def main():
    boards = [port for port in list_ports.comports() if (port.vid, port.pid) == (VID, PID)]
    if len(boards) != 1:
        raise SystemExit(f"Подключите одну плату Pico. Найдено плат: {len(boards)}.")
    board = boards[0]
    started = datetime.now().isoformat(timespec="seconds")
    try:
        answers = read_passport(board.device)
        validate_passport(answers, board.serial_number)
    except (serial.SerialException, ValueError) as error:
        raise SystemExit(str(error)) from error

    lines = [
        "задание: 1.3.7",
        f"проект: {PROJECT}",
        f"устройство: {board.vid:04x}:{board.pid:04x}",
        f"серийный номер: {board.serial_number}",
        f"порт: {board.device}",
        f"начало: {started}",
        f"{0:8.3f} --> i",
        *(f"{elapsed:8.3f} <-- {line}" for elapsed, line in answers),
        f"итог: принято строк {len(answers)}",
    ]
    LOG_PATH.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Паспорт записан в {LOG_PATH}")


if __name__ == "__main__":
    main()
