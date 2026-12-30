"""Where pc_game.exe writes, by the program's own rule, for the commands of a Windows step (m7-winroot20a). The rule, from src/pc/game/pc_main.c: the
data root is the folder of the program, or --data-root; an output option's file counts from that root and must lie under its build/;
--save-card NAME is build/pc/cards/NAME there. A card given with --card1 counts from the current folder, and 2.0 keeps its own beside it."""
from pathlib import PureWindowsPath
import re

OUTPUTS = {'--ramhash': 1, '--dump-frame': 2, '--dump-at': 2}       # the option: which word behind it is the file


def words(command):
    """The words of a command as the program gets them: a space splits outside quotes only."""
    return [m.group().replace('"', '') for m in re.finditer(r'(?:"[^"]*"|[^\s"])+', command)]


def written(folder, commands):
    """Every file the pc_game.exe commands of a step write; AssertionError for one the program refuses."""
    cwd, files = PureWindowsPath(folder), set()
    for command in (part.strip() for line in commands for part in line.split('&&')):
        if command.startswith('cd /d '):
            cwd = PureWindowsPath(folder) / words(command)[2]
            continue
        args = words(command)
        if not args or not re.search(r'(?:^|\\)(?:pc_game|Mega Man Legends)\.exe$', args[0]):
            continue
        root = cwd / args[args.index('--data-root') + 1] if '--data-root' in args else (cwd / args[0]).parent
        for i, word in enumerate(args):
            if word in OUTPUTS:
                file = root / args[i + OUTPUTS[word]]
            elif word == '--save-card':
                file = root / 'build/pc/cards' / args[i + 1]
            elif word == '--card1' and '--card1-scratch' not in args:
                card = cwd / args[i + 1]
                files.add(card.with_name(card.stem + '-2.0' + card.suffix))
                continue
            else:
                continue
            assert file.is_relative_to(root / 'build'), f'{word} {file}: not under {root}\\build'
            files.add(file)
    return files


def astray(folder, commands, outputs):
    """The files the step fetches from places where the program does not write them."""
    files = written(folder, commands)
    return [name for name in outputs if PureWindowsPath(folder) / name not in files]


def without_root(commands):
    return [re.sub(r' --data-root (?:"[^"]*"|\S+)', '', command) for command in commands]
