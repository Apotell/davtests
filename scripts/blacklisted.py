import os
import platform

# If you are adding a new entry, please include a short comment
# explaining why the specific test is blacklisted.

_unix_black_list = set([name.lower() for name in [
  # 'Earlgrey_nexysvideo/synth/Earlgrey_nexysvideo',    # ram size in ci machines
  'wav-lpddr-hw/verif/run/Lpddr',
  # 'Rsd/Processor/Src/Rsd',                            # Out of memory on CI machines
  'SimpleParserTest/SimpleParserTestCache',           # race condition
]])

_windows_black_list = _unix_black_list.union(set([name.lower() for name in [
]]))

_msys2_black_list = _unix_black_list.union(set([name.lower() for name in [
]]))


def is_blacklisted(name):
  if platform.system() == 'Windows':
    blacklist = _msys2_black_list if 'MSYSTEM' in os.environ else _windows_black_list
  else:
    blacklist = _unix_black_list
  return name.lower() in blacklist
