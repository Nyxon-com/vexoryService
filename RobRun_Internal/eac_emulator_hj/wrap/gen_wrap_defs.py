import sys, pefile
proxy = sys.argv[1]
pe = pefile.PE(proxy, fast_load=True)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
names = sorted(e.name.decode() for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name)
with open('wrapper.def', 'w') as f:
    f.write('LIBRARY EOSSDK-Win64-Shipping\nEXPORTS\n')
    for n in names:
        f.write(f'    {n}=EOSSDK_HJ.{n}\n')
with open('EOSSDK_HJ.def', 'w') as f:
    f.write('LIBRARY EOSSDK_HJ\nEXPORTS\n')
    for n in names:
        f.write(f'    {n}\n')
print('exports', len(names))
