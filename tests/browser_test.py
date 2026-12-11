from pathlib import Path
from playwright.sync_api import sync_playwright
import mido, io, time
html=Path(__file__).resolve().parents[1]/'web'/'MIDInfinity_Motion_0.1.html'
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox']); errors=[]
    for viewport in [{'width':1100,'height':800},{'width':390,'height':844}]:
        page=browser.new_page(viewport=viewport,accept_downloads=True);page.on('pageerror',lambda e:errors.append(str(e)));page.set_content(html.read_text());page.wait_for_timeout(100)
        assert page.locator('#engine option').count()==16
        hashes=page.evaluate('''()=>{let result=[];for(let i=0;i<16;i++){s.engine=i;generate();result.push(Array.from(midi()).join(','))}s={...defaults};generate();sync();draw();return new Set(result).size}''');assert hashes==16
        page.locator('#bars').fill('4');page.locator('#bars').press('Tab');assert page.evaluate('duration()')==15360
        box=page.locator('#graph').bounding_box();page.mouse.move(box['x']+60,box['y']+30);page.mouse.down();page.mouse.move(box['x']+120,box['y']+100,steps=5);page.mouse.up();assert page.evaluate('history.length')>=2
        page.locator('#undo').click();page.locator('#redo').click()
        with page.expect_download() as d:page.locator('#midi').click()
        mf=mido.MidiFile(d.value.path()); assert mf.ticks_per_beat==960 and sum(m.time for m in mf.tracks[0])==15360;assert any(m.type=='control_change' for m in mf.tracks[0]);assert not any(m.type=='note_on' for m in mf.tracks[0]);
        result=page.evaluate('''()=>{s={...defaults,bars:128,beats:12,resolution:96};let a=performance.now();generate();let b=performance.now();let bytes=midi();return {points:points.length,generateMs:b-a,exportMs:performance.now()-b,bytes:bytes.length}}''');assert result['points']==147457; print(viewport,result)
        page.close()
    browser.close();assert not errors,errors
print('Desktop/mobile Chromium: 16 engines, paint, undo/redo, MIDI file and max length passed')
