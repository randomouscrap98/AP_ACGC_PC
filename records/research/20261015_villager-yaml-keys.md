# Villager yaml keys: OptionSet key validation (2026-10-15)

Question (archive/v3_plan.md "Smaller TODOs"): Villager Blacklist / Starting Villagers need "Punchy (Lazy)" keys. Can we
accept bare "Punchy" too? Checked in the vendored clone `ignore/Archipelago` (AP 0.6.7, commit debe4cf).

## How AP validates keys (Archipelago/Options.py)
- `FreezeValidKeys` (:835): class creation copies `valid_keys` into frozenset `_valid_keys`.
- `VerifyKeys` (:844): `valid_keys_casefold = False` (:847). `verify_keys` (:853): `extra = values - _valid_keys`,
  where values are casefolded first only if `valid_keys_casefold` (:856). `_valid_keys` is NOT casefolded, so
  casefold only works if `valid_keys` are written lowercase. It never rewrites `self.value`: the world gets the
  yaml text as typed (OoT `LogicTricks`, worlds/oot/Options.py:1283, stores lowercase keys and casefolds the
  value again itself, worlds/oot/__init__.py:317). Only users in the clone: OoT (sm has it commented out).
- `verify` (:864): `verify_keys`, then optional item/location name-group expansion. No alias hook.
- `OptionDict`/`OptionCounter` (:898/:930) and `OptionList` (:971) use the same `VerifyKeys`; Counter adds min/max.
- `OptionSet` (:1001): `__init__` (:1006) does `set(value)`; `from_text` (:1012) splits on commas or keeps a
  `random*` string; `from_any` (:1020) -> `cls(list)` or `from_text`; `verify` (:1025) fills `random*` from
  `sorted(valid_keys)` (:1051), then `VerifyKeys.verify`.
- Generate.py:504-518 `handle_option`: `option.from_any(yaml value or default)`, then `.verify(world, ...)`.
- Options Creator / weighted options pages (WebHostLib/templates/*Options/*.html, macros.html:144/210) list
  `valid_keys` as checkboxes: keep `valid_keys` = the canonical keys and the Creator still shows personalities.

## Normalizing subclass: works
Override `__init__` (all paths go through it: `from_any`, `from_text`, default, random), map aliases to the
canonical key, leave unknown strings as-is so `verify_keys` still rejects them:
```python
ALIASES = {k.casefold(): k for k in VILLAGER_KEYS} | {n.casefold(): villager_key(n) for n in VILLAGERS}
class VillagerBlacklist(OptionSet):
    valid_keys = VILLAGER_KEYS
    def __init__(self, value, random_str=None):
        super().__init__([ALIASES.get(str(k).strip().casefold(), k) for k in value], random_str)
```
No `valid_keys_casefold` needed (the alias map is already case-insensitive). `world.py:64 villager_indices` keeps
working unchanged (values are canonical).

Scratch test `/tmp/claude-1001/spheres/villager_keys_test.py` (run via ap_env.sh; from_any + verify like Generate):
| input | current class | casefold, canonical keys | casefold, lowercase keys | normalizing subclass |
|---|---|---|---|---|
| "Punchy (Lazy)" | ok | ERROR (keys not lowercase) | - | "Punchy (Lazy)" |
| "Punchy" | ERROR | - | - | "Punchy (Lazy)" |
| "punchy (lazy)" / "PUNCHY (lazy)" | ERROR | - | ok, value stays "PUNCHY (lazy)" | "Punchy (Lazy)" |
| "personality: cranky" | - | - | - | "Personality: Cranky" |
| "Punchy, Bob (Lazy)" (text) | - | - | - | both canonical |
| "Punchyy" | - | - | - | ERROR (invalid key) |
| "random-range-2-2" | - | - | - | 2 random canonical keys |

## Name collisions (villagers.py, 218 villagers)
- No duplicate names, also none case-insensitive, so bare names are unambiguous.
- "Snooty" is a villager (Snooty personality) and a personality name: bare "Snooty" = the villager, the
  personality stays "Personality: Snooty". Harmless, maybe worth a docstring line.
- No name starts with "random" (AP's test_option_set_keys_random) or "Personality".

---
_Migrated from the legacy notes repository (research/villager_yaml_keys.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
