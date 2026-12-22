"""Print the git commands that port one planned PR's cpp files from their best branch.
Usage: python -I port.py P17 [plan_assignment.tsv]   (dry run: prints, never executes)"""
import csv,sys,collections
pr=sys.argv[1]; tsv=sys.argv[2] if len(sys.argv)>2 else __file__.replace('port.py','plan_assignment.tsv')
REMOTE={'gynt':'gynt','sourcehold':'origin'}
by=collections.defaultdict(list)
for r in csv.DictReader(open(tsv),delimiter='\t'):
    if r['pr'].split()[0]!=pr or r['best_source']=='main': continue
    owner,branch=r['best_source'].split('-OpenSHC/',1)
    by[(REMOTE.get(owner,owner),branch)].append(r)
for (rem,br),rs in sorted(by.items()):
    if rem not in REMOTE.values(): print(f'git remote add {rem} https://github.com/{rem}/OpenSHC  # once')
    print(f'git fetch {rem} {br}')
    for r in rs: print(f'git checkout {rem}/{br} -- src/OpenSHC/{r["cpp"]}   # {r["address"]} {r["best_pct"]}%')
print('# build list: add these to cmake/openshc-sources.txt.local')
for rs in by.values():
    for r in rs: print('#   src/OpenSHC/'+r['cpp'])
