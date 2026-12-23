"""Readers for an installed Starfield: plugins, string tables, BA2 archives, NIF/.mesh geometry and materials.

Own code, MIT. Read-only on the game. Whatever it extracts or caches is derived from game files: keep it under
`_local/` or a scratch folder. See `.claude/skills/game-data/SKILL.md`.

    from gamedata import GameData
    gd = GameData()                              # LS_DATA names the Data folder
    gd.get('gJumpHeight')                        # a record by editor id, 'plugin:local' or load order form id
    for rec in gd.records('CSTY'):               # winning records of one type, decoded one at a time
        rec['edid'], rec['general']['offensive_mult']
"""
from .db import GameData

__all__ = ['GameData']
