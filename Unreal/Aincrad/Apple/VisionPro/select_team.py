#!/usr/bin/env python3
"""Use the sole local Apple Development certificate OU. No private key export."""
import os, re, subprocess
from pathlib import Path
def local_team():
    team=os.environ.get('SAO_TEAM_ID')
    if team and re.fullmatch(r'[A-Z0-9]{10}',team):return team
    listing=subprocess.check_output(['security','find-identity','-v','-p','codesigning'],text=True)
    teams=set()
    for digest,identity in re.findall(r'([A-Fa-f0-9]{40})\s+"((?:Apple Development|iPhone Developer):[^"]+)"',listing):
        pem=subprocess.check_output(['security','find-certificate','-a','-c',identity,'-p'])
        for cert in re.findall(b'-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----',pem,re.S):
            content=subprocess.check_output(['openssl','x509','-noout','-subject','-nameopt','RFC2253','-fingerprint','-sha1'],input=cert).decode()
            group=re.search(r'\bOU=([A-Z0-9]{10})(?:,|$)',content,re.M)
            if group and digest.upper() in content.replace(':','').upper():teams.add(group[1])
    if len(teams)==1:return teams.pop()
    raise SystemExit('No unique Apple Development team. Select one in Xcode or set SAO_TEAM_ID.')
if __name__=='__main__':
    config=Path(__file__).with_name('Local.xcconfig')
    if not config.exists():
        team=local_team()
        config.write_text('// Local only. Retained across rebuilds.\nDEVELOPMENT_TEAM = '+team+'\nPRODUCT_BUNDLE_IDENTIFIER = local.sao.'+team.lower()+'.aincrad\n')
        print('Configured one local Apple Development team. Distinct app identifier.')
    else:print('Keeping the existing signing settings.')
