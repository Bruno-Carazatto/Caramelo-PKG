"""Storage panel/browser integration. The extended-HD response is explicitly mocked."""
from pathlib import Path
from playwright.sync_api import sync_playwright, expect

with sync_playwright() as p:
    browser=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
    try:
        page=browser.new_page(viewport={'width':1280,'height':900})
        errors=[]
        page.on('pageerror',lambda error:errors.append(str(error)))
        page.goto('http://127.0.0.1:8130')
        page.wait_for_load_state('networkidle')
        # Actual host endpoint must not advertise external destinations or create
        # one merely by querying the volume list.
        raw=page.request.get('http://127.0.0.1:8130/api/storage').json()
        assert raw['external_downloads_enabled'] is False
        assert [d['id'] for d in raw['drives']]==['internal','ext0','ext1']
        assert raw['drives'][0]['free']>=0
        assert len(page.request.get('http://127.0.0.1:8130/api/fs/roots').json()['roots'])==1
        for bad in ['internal','../user/app','ext2']:
            assert not page.request.post('http://127.0.0.1:8130/api/storage/verify',data={'id':bad}).ok
        state={'test':'not_run','status':'available'}
        host_roots=page.request.get('http://127.0.0.1:8130/api/fs/roots').json()['roots']
        def destinations(route):
            roots=list(host_roots)
            if state.get('runtime',{}).get('write_test')=='passed':
                roots.append({'path':'/mnt/ext0/ps4dm/downloads','free':1024**4,'total':2*1024**4,'managed':True,'available_slots':8})
            route.fulfill(json={'roots':roots})
        page.route('**/api/download-destinations',destinations)
        def volumes(route):
            route.fulfill(json={'external_downloads_enabled':False,'drives':[
                {'id':'internal','name':'Armazenamento interno','path':'/data/ps4dm/downloads','status':'available','free':100*1024**3,'total':400*1024**3,'read_only':0},
                {'id':'ext0','name':'HD estendido 1','path':'/mnt/ext0','status':state['status'],'free':1024**4 if state['status']=='available' else -1,'total':2*1024**4 if state['status']=='available' else -1,'read_only':0,'write_test':state['test'],'runtime':state.get('runtime',{})},
                {'id':'ext1','name':'HD estendido 2','path':'/mnt/ext1','status':'not_connected','free':-1,'total':-1,'read_only':-1,'write_test':'not_run'}]})
        page.route('**/api/storage',volumes)
        calls=[]
        def verify(route):
            calls.append(route.request.post_data_json)
            assert route.request.post_data_json=={'id':'ext0'}
            state['test']='passed'
            route.fulfill(json={'ok':True})
        page.route('**/api/storage/verify',verify)
        page.get_by_role('button',name='Configurações',exact=True).click()
        expect(page.locator('#storage-list')).to_contain_text('1.0 TiB')
        card=page.locator('#storage-list article').filter(has=page.get_by_role('heading',name='HD estendido 1',exact=True))
        button=card.get_by_role('button',name='Verificar pasta do Caramelo',exact=True)
        page.once('dialog',lambda dialog:dialog.dismiss())
        button.click()
        assert calls==[]
        page.once('dialog',lambda dialog:dialog.accept())
        button.click()
        expect(card).to_contain_text('Escrita, leitura e limpeza do arquivo de teste passaram.')
        assert calls==[{'id':'ext0'}]
        state['status']='permission_denied'
        page.locator('#storage-refresh').click()
        expect(card).to_contain_text('O console não permitiu consultar este volume.')
        expect(card).to_contain_text('Livre: Indisponível / Total: Indisponível')
        expect(button).to_be_disabled()
        Path('build/screenshots').mkdir(parents=True,exist_ok=True)
        page.screenshot(path='build/screenshots/armazenamento-web-diagnostico.png',full_page=True)
        page.set_viewport_size({'width':390,'height':844})
        assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth')
        page.screenshot(path='build/screenshots/armazenamento-web-mobile.png',full_page=True)
        state['status']='diagnostic_only'
        state['runtime']={'ready':True,'write_test':'not_passed','claimed':False,'download_state':'idle','bytes':0,'total':-1,'file':'/mnt/ext0/ps4dm/downloads/caramelo-test.bin'}
        page.locator('#storage-refresh').click()
        runtime_button=card.get_by_role('button',name='Testar escrita em uso',exact=True)
        expect(runtime_button).to_be_enabled()
        start=card.get_by_role('button',name='Baixar arquivo de teste no HD',exact=True)
        expect(start).to_be_disabled()
        state['runtime']['write_test']='passed'
        page.once('dialog',lambda dialog:dialog.accept())
        runtime_button.click()
        expect(page.locator('#folder option')).to_have_count(2)
        page.locator('#folder').select_option('/mnt/ext0/ps4dm/downloads',force=True)
        expect(page.locator('#space-note')).to_contain_text('sem limite de 64 MiB')
        expect(page.locator('#space-note')).to_contain_text('8 reservas')
        page.get_by_role('button',name='Downloads',exact=True).click()
        page.locator('#folder').select_option('/mnt/ext0/ps4dm/downloads')
        normal=[]
        def enqueue(route):
            normal.append(route.request.post_data_json);route.fulfill(json={'ok':True,'id':99})
        page.route('**/api/downloads',enqueue)
        page.locator('#url').fill('http://127.0.0.1/arquivo-grande.pkg')
        with page.expect_response('**/api/downloads'):
            page.get_by_role('button',name='Iniciar download',exact=True).click()
        assert normal==[{'url':'http://127.0.0.1/arquivo-grande.pkg','dir':'/mnt/ext0/ps4dm/downloads','connections':8,'insecure':False}],normal
        expect(page.locator('#folder')).to_have_value('/mnt/ext0/ps4dm/downloads')
        page.screenshot(path='build/screenshots/b29-fila-hd-mobile.png',full_page=True)
        page.set_viewport_size({'width':1280,'height':900})
        page.screenshot(path='build/screenshots/b29-fila-hd-desktop.png',full_page=True)
        page.get_by_role('button',name='Configurações',exact=True).click()
        page.locator('#storage-refresh').click()
        expect(start).to_be_enabled()
        card.get_by_role('textbox',name='URL do download experimental para o HD').fill('http://127.0.0.1/test.bin')
        downloads=[]
        def begin(route):
            downloads.append(route.request.post_data_json)
            state['runtime'].update(claimed=True,download_state='running',bytes=1024)
            route.fulfill(json={'ok':True})
        page.route('**/api/storage/download-test',begin)
        page.once('dialog',lambda dialog:dialog.accept())
        with page.expect_response('**/api/storage/download-test'):
            start.click()
        expect(start).to_be_disabled()
        assert downloads==[{'id':'ext0','url':'http://127.0.0.1/test.bin'}],downloads
        state['runtime'].update(download_state='done',bytes=4096,total=4096)
        page.locator('#storage-refresh').click()
        expect(card.get_by_role('link',name='Baixar copia para conferir integridade')).to_have_attribute('href','/api/storage/download-test/data?id=ext0')
        assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth')
        # Cleanup confirmation and pending-name status; backend deletion is covered by the real API test.
        cleanup={'id':91,'name':'limpeza.pkg','dir':'/mnt/ext0/ps4dm/downloads','stored_path':'/mnt/ext0/ps4dm/downloads/caramelo-queue-1-1-1.bin','external':True,'delete_pending':False,'state':'done','size':4096,'done':4096}
        def queue_state(route):route.fulfill(json={'platform':'host','version':'0.1.29','build':30,'downloads':[cleanup]})
        page.route('**/api/state',queue_state)
        page.get_by_role('button',name='Downloads',exact=True).click()
        erase=page.get_by_role('button',name='Excluir arquivo do HD',exact=True)
        expect(erase).to_be_visible()
        deletions=[]
        def remove_content(route):
            deletions.append(route.request.url);cleanup.update(delete_pending=True,done=0,size=0)
            route.fulfill(json={'ok':True,'content_released':True,'unlink_on_reopen':True})
        page.route('**/api/downloads/91/delete-file',remove_content)
        page.once('dialog',lambda dialog:dialog.dismiss());erase.click();assert deletions==[]
        page.once('dialog',lambda dialog:dialog.accept())
        with page.expect_response('**/api/downloads/91/delete-file'):erase.click()
        expect(page.locator('#queue')).to_contain_text('nome físico será removido ao reabrir')
        expect(erase).to_have_count(0)
        expect(page.locator('#queue a[href="/api/download-data?id=91"]')).to_have_count(0)
        assert len(deletions)==1
        page.screenshot(path='build/screenshots/b30-limpeza-pendente.png',full_page=True)
        # Explicit read-only metadata preview; no install action is exposed.
        cleanup.update(delete_pending=False,done=6619136,size=6619136)
        def metadata(route):route.fulfill(json={'ok':True,'package':{'title':'Caramelo PKG Test b31','title_id':'PSDM00004','content_id':'IV0000-PSDM00004_00-PS4DOWNLOADMGR00','app_version':'0.40','category':'gd','size':6619136,'is_self':True,'signature_checked':False,'inspection_only':True,'install_available':False}})
        page.route('**/api/downloads/91/pkg-info',metadata)
        analyze=page.get_by_role('button',name='Analisar PKG',exact=True)
        expect(analyze).to_be_visible();analyze.click()
        expect(page.locator('#pkg-preview')).to_be_visible()
        expect(page.locator('#pkg-preview-body')).to_contain_text('PSDM00004')
        expect(page.locator('#pkg-preview')).to_contain_text('Assinatura não verificada')
        page.screenshot(path='build/screenshots/b32-pkg-preview.png',full_page=True)
        page.locator('#pkg-preview-close').click();expect(page.locator('#pkg-preview')).not_to_be_visible()
        assert page.request.get('http://127.0.0.1:8130/api/install/status').json()['probed'] is False
        page.get_by_role('button',name='Configurações',exact=True).click()
        page.locator('#install-probe').click()
        expect(page.locator('#install-probe-status')).to_contain_text('Nenhum pacote instalado')
        status=page.request.get('http://127.0.0.1:8130/api/install/status').json()
        assert status['probed'] and not status['install_enabled'] and status['tasks_registered']==0
        assert errors==[],errors
        print('test_storage_ui: real read-only API, external roots fenced, invalid IDs, explicit verification, simulated HD/capacity/errors and mobile layout passed')
    finally:
        browser.close()
