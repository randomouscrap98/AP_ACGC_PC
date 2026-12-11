# Every option's possible values, as plain JSON: Choice / Toggle -> {name: value}, Range -> [start, end] (+ named
# values), OptionSet / OptionList -> sorted valid keys, anything else -> its class kind. freeze.py writes it per
# release (option_values.json); check_compat.py compares the options whose key the client reads.
from Options import Choice, OptionList, OptionSet, Range


def option_values(options_dataclass) -> dict:
    out = {}
    for key, cls in sorted(options_dataclass.type_hints.items()):
        if issubclass(cls, Choice):  # Toggle too
            out[key] = {"choice": dict(sorted(cls.options.items()))}
        elif issubclass(cls, Range):
            out[key] = {"range": [cls.range_start, cls.range_end],
                        "named": dict(sorted(getattr(cls, "special_range_names", {}).items()))}
        elif issubclass(cls, (OptionSet, OptionList)):
            out[key] = {"keys": sorted(getattr(cls, "valid_keys", ()) or ())}
        else:
            out[key] = {"kind": cls.__mro__[1].__name__}
    return out
