"""Home/catalog integration against a temporary host server; no PS4 required."""
from pathlib import Path
from playwright.sync_api import sync_playwright, expect

OUT = Path('build/screenshots')
OUT.mkdir(parents=True, exist_ok=True)
with sync_playwright() as p:
    browser = p.chromium.launch(executable_path='/usr/bin/chromium', headless=True, args=['--no-sandbox'])
    try:
        page = browser.new_page(viewport={'width': 1920, 'height': 1080})
        errors = []
        page.on('pageerror', lambda error: errors.append(str(error)))
        page.goto('http://127.0.0.1:8130')
        page.wait_for_load_state('networkidle')
        expect(page.locator('#connection')).to_contain_text('Modo de desenvolvimento')
        # Brand artwork must be embedded in the server, with exact PNG bytes.
        artwork = page.request.get('http://127.0.0.1:8130/assets/logo.png')
        assert artwork.ok and artwork.headers['content-type'].startswith('image/png')
        assert artwork.body() == Path('assets/brand/logo.png').read_bytes()
        assert page.locator('.brand-mark').evaluate('(img) => img.complete && img.naturalWidth === 512')
        assert page.locator('.hero-logo').evaluate('(img) => img.complete && img.naturalWidth === 512')
        assert page.locator('nav button').all_text_contents() == ['Início', 'PKGs Baixados', 'Downloads', 'Configurações']
        expect(page.locator('#home-panel')).to_be_visible()
        expect(page.locator('#catalog-count')).to_have_text('0 links')
        assert page.evaluate('document.documentElement.scrollHeight <= window.innerHeight'), 'Home must fit 1080p'
        page.screenshot(path=str(OUT / 'inicio-vazio-tv.png'), full_page=True)
        page.locator('#hero-primary').click()
        expect(page.get_by_role('dialog')).to_be_visible()
        page.locator('#pkg-name').fill('Pacote de teste local.pkg')
        page.locator('#pkg-url').fill('http://127.0.0.1:8999/pacote-de-teste.pkg')
        page.get_by_role('button', name='Salvar no catálogo', exact=True).click()
        expect(page.locator('#catalog-count')).to_have_text('1 link')
        expect(page.locator('#hero-title')).to_have_text('Pacote de teste local.pkg')
        page.locator('#sync-links').click()
        expect(page.locator('#message')).to_contain_text('Lista salva no PS4')
        shared = page.request.get('http://127.0.0.1:8130/api/catalog').json()['items']
        assert any(item['name'] == 'Pacote de teste local.pkg' for item in shared)
        status = page.request.get('http://127.0.0.1:8130/api/state').json()['native_ui']
        assert status['available'] is False  # host has no PS4 VideoOut hardware
        assert not page.request.post('http://127.0.0.1:8130/api/catalog', data={'items':[{'url':'file:///private'}]}).ok
        page.reload()
        expect(page.locator('#hero-title')).to_have_text('Pacote de teste local.pkg')
        page.locator('#hero-primary').click()
        expect(page.locator('#downloads-panel')).to_be_visible()
        expect(page.locator('#url')).to_have_value('http://127.0.0.1:8999/pacote-de-teste.pkg')
        # Selecting a catalog item must not start a download without confirmation.
        expect(page.locator('#queue .download')).to_have_count(0)
        page.get_by_role('button', name='Início', exact=True).click()
        page.locator('#import-links').click()
        page.locator('#pkg-list').fill('http://127.0.0.1:8999/pacote-de-teste.pkg\nhttps://example.com/Outro.pkg\njavascript:alert(1)')
        page.get_by_role('button', name='Salvar no catálogo', exact=True).click()
        expect(page.locator('#link-error')).to_contain_text('Use apenas links diretos')
        expect(page.locator('#catalog-count')).to_have_text('1 link')
        page.locator('#pkg-list').fill('http://127.0.0.1:8999/pacote-de-teste.pkg\nhttps://example.com/Outro.pkg\nhttps://example.com/Último.pkg')
        page.get_by_role('button', name='Salvar no catálogo', exact=True).click()
        expect(page.locator('#catalog-count')).to_have_text('3 links')
        cards = page.locator('#catalog [data-index]')
        cards.first.focus()
        page.keyboard.press('ArrowRight')
        expect(cards.nth(1)).to_be_focused()
        expect(page.locator('#hero-title')).to_have_text('Outro.pkg')
        page.keyboard.press('Enter')
        expect(page.locator('#url')).to_have_value('https://example.com/Outro.pkg')
        page.locator('#home-tab').click()
        page.locator('#add-link').click()
        page.locator('#pkg-url').fill('https://example.com/x.pkg')
        page.locator('#pkg-name').fill('<img src=x onerror=alert(1)>')
        page.get_by_role('button', name='Salvar no catálogo', exact=True).click()
        expect(page.locator('#hero-title')).to_have_text('<img src=x onerror=alert(1)>')
        assert page.locator('#hero-title img').count() == 0
        cards.first.focus()
        page.screenshot(path=str(OUT / 'inicio-catalogo-teste-tv.png'), full_page=True)
        # Dialog focus cannot escape to the background, Escape restores the opener.
        page.locator('#add-link').click()
        page.locator('#pkg-name').focus()
        page.keyboard.press('Shift+Tab')
        expect(page.get_by_role('button', name='Salvar no catálogo', exact=True)).to_be_focused()
        page.keyboard.press('Tab')
        expect(page.locator('#pkg-name')).to_be_focused()
        page.keyboard.press('Escape')
        expect(page.get_by_role('dialog')).not_to_be_visible()
        expect(page.locator('#add-link')).to_be_focused()
        # No pretense of zero free space on a refused storage query.
        mobile = browser.new_page(viewport={'width': 390, 'height': 844})
        mobile.route('**/api/fs/roots', lambda route: route.fulfill(json={'roots': [{'path': '/data/ps4dm/downloads', 'free': -1, 'total': -1, 'space_error': 'permission_denied'}]}))
        mobile.goto('http://127.0.0.1:8130')
        expect(mobile.locator('#home-storage')).to_have_text('Espaço indisponível')
        mobile.screenshot(path=str(OUT / 'inicio-mobile.png'), full_page=True)
        for width in [390, 768, 1280, 1920]:
            page.set_viewport_size({'width': width, 'height': 1080})
            assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth'), width
        # Persistence failures must keep the dialog open and explain the failure.
        mobile.evaluate("() => { Storage.prototype.setItem=function(){throw new Error('blocked')}; }")
        mobile.locator('#hero-primary').click()
        mobile.locator('#pkg-url').fill('https://example.com/no-save.pkg')
        mobile.get_by_role('button', name='Salvar no catálogo', exact=True).click()
        expect(mobile.locator('#link-error')).to_contain_text('Não foi possível salvar')
        expect(mobile.locator('#catalog-count')).to_have_text('0 links')
        # Standard-mapped gamepad input is simulated here; this is not a PS4 hardware test.
        page.set_viewport_size({'width': 1920, 'height': 1080})
        page.evaluate("""() => {
            window.testPad = {mapping:'standard',buttons:Array.from({length:16},()=>({pressed:false}))};
            Object.defineProperty(navigator,'getGamepads',{value:()=>[window.testPad]});
            window.testPad.buttons[5].pressed=true;
        }""")
        expect(page.locator('#files-tab')).to_have_attribute('aria-pressed', 'true')
        page.evaluate('window.testPad.buttons[5].pressed=false')
        page.wait_for_timeout(80)
        page.evaluate('window.testPad.buttons[4].pressed=true')
        expect(page.locator('#home-tab')).to_have_attribute('aria-pressed', 'true')
        assert errors == [], errors
        print('test_home: catalog persistence/import, invalid links, safe titles, download handoff, keyboard, modal focus, storage errors and responsive layouts passed')
    finally:
        browser.close()
