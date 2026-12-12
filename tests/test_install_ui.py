"""Real page, explicit mocked installation responses; no platform services."""
import os
from playwright.sync_api import sync_playwright,expect
with sync_playwright() as p:
 browser=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
 try:
  page=browser.new_page(viewport={'width':1280,'height':900});errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
  pkg={'title':'Aplicativo de teste','title_id':'TEST00001','content_id':'IV0000-TEST00001_00-PS4DOWNLOADMGR00','app_version':'0.40','size':16384}
  install={'available':True,'state':'idle','busy':False,'task_id':-1,'progress':{},'package':pkg}
  queue=[{'id':44,'name':'test.pkg','dir':'/data/ps4dm/downloads','state':'done','size':16384,'done':16384,'delete_pending':False}]
  def state(route):route.fulfill(json={'platform':'ps4','version':'0.1.32','build':33,'downloads':queue,'installer':install})
  page.route('**/api/state',state)
  calls=[]
  def prepare(route):calls.append(('prepare',route.request.post_data_json));install.update(state='prepared');route.fulfill(json={'ok':True,'confirmation':'test-confirmation-44','package':pkg})
  def discard(route):calls.append(('discard',route.request.post_data_json));install.update(state='idle');route.fulfill(json={'ok':True})
  def confirm(route):calls.append(('confirm',route.request.post_data_json));install.update(state='running',task_id=77,busy=True,progress={'bytes_total':4294967338,'length_total':5368709120});route.fulfill(json={'ok':True})
  page.route('**/api/install/prepare',prepare);page.route('**/api/install/discard',discard);page.route('**/api/install/confirm',confirm)
  page.goto(os.environ.get('PS4DM_UI_BASE','http://127.0.0.1:8130'));page.get_by_role('button',name='Downloads',exact=True).click()
  page.get_by_role('button',name='Preparar instalação',exact=True).click()
  expect(page.locator('#install-preview')).to_be_visible();expect(page.locator('#install-preview-body')).to_contain_text('TEST00001')
  expect(page.locator('#install-confirm')).to_be_disabled();assert [c[0] for c in calls]==['prepare']
  page.locator('#install-dismiss').click();expect(page.locator('#install-preview')).not_to_be_visible()
  assert [c[0] for c in calls]==['prepare','discard']
  page.get_by_role('button',name='Preparar instalação',exact=True).click();page.locator('#install-consent').check()
  expect(page.locator('#install-confirm')).to_be_enabled();page.set_viewport_size({'width':390,'height':844});assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth');page.set_viewport_size({'width':1280,'height':900});page.screenshot(path='build/screenshots/b33-confirmacao-pkg.png',full_page=True)
  page.locator('#install-confirm').click();expect(page.locator('#install-preview')).not_to_be_visible()
  assert calls[-1]==('confirm',{'download_id':44,'confirmation':'test-confirmation-44','confirmed':True})
  expect(page.locator('#install-task')).to_contain_text('Instalação em andamento');expect(page.locator('#install-task progress')).to_have_attribute('max','5368709120')
  page.screenshot(path='build/screenshots/b33-progresso-instalacao.png',full_page=True)
  install.update(state='system_reported',busy=False,system_exists=True)
  expect(page.locator('#install-task')).to_contain_text('Confira sua abertura no PS4')
  page.set_viewport_size({'width':390,'height':844});assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth')
  acks=[]
  def ack(route):acks.append(route.request.post_data_json);install.update(state='idle');route.fulfill(json={'ok':True})
  page.route('**/api/install/acknowledge',ack);install.update(state='interrupted')
  checked=page.get_by_role('button',name='Já conferi a tarefa no PS4',exact=True);expect(checked).to_be_visible()
  page.once('dialog',lambda d:d.dismiss());checked.click();assert not acks
  page.once('dialog',lambda d:d.accept());checked.click()
  expect(page.locator('#install-task')).not_to_be_visible();assert acks==[{'checked_in_ps4':True}]
  assert not errors,errors
  print('install_ui: package identity, no auto-confirm, dismiss, checked consent, exact confirmation body, 64-bit progress and OS-result wording passed (mocked responses)')
 finally:browser.close()
