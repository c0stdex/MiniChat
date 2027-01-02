const $ = s => document.querySelector(s)
const icons = {
  panel:'M3 4h18v16H3z M9 4v16', plus:'M12 5v14M5 12h14',
  search:'M18 10a8 8 0 1 1-16 0 8 8 0 1 1 16 0M16 16l6 6',
  gear:'M9 5l1-3h4l1 3 2 1 3-.4 2 3.5-2 2v2l2 2-2 3.5-3-.5-2 1-1 3h-4l-1-3-2-1-3 .5-2-3.5 2-2v-2l-2-2 2-3.5 3 .4z M16 12a4 4 0 1 1-8 0 4 4 0 1 1 8 0',
  cube:'M12 2l9 5v10l-9 5-9-5V7z M3 7l9 5 9-5M12 12v10',
  down:'M6 9l6 6 6-6', up:'M12 20V4m-7 7 7-7 7 7', arrow:'M5 19 19 5M6 5h13v13',
  code:'M7 6l-6 6 6 6M17 6l6 6-6 6M14 3l-4 18',
  book:'M12 6Q8 3 2 4v15q6-1 10 2 4-3 10-2V4q-6-1-10 2v15',
  bulb:'M9 17c0-3-4-4-4-9a7 7 0 0 1 14 0c0 5-4 6-4 9zM10 21h4',
  clip:'M20 11l-9 9a6 6 0 0 1-8-8L13 2a4 4 0 0 1 6 6L9 18a2 2 0 0 1-3-3l9-9',
  sliders:'M3 7h3m5 0h10M3 17h10m5 0h3M11 7a2.5 2.5 0 1 1-5 0 2.5 2.5 0 1 1 5 0M18 17a2.5 2.5 0 1 1-5 0 2.5 2.5 0 1 1 5 0',
  lock:'M5 10h14v11H5zM8 10V7a4 4 0 1 1 8 0v3M12 15v2', x:'M6 6l12 12M6 18 18 6',
  chat:'M20 16a3 3 0 0 1-3 3H9l-6 3V7a3 3 0 0 1 3-3h11a3 3 0 0 1 3 3z',
  trash:'M3 6h18M9 6V3h6v3M6 6l1 15h10l1-15M10 10v7m4-7v7',
  copy:'M9 9h12v12H9zM5 15H3V3h12v2', stop:'M6 6h12v12H6z'
}
function icon(name){
  return `<svg viewBox="0 0 24 24" fill="${name==='stop'?'currentColor':'none'}" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="${icons[name]}"/></svg>`
}
document.querySelectorAll('[data-i]').forEach(el => el.innerHTML=icon(el.dataset.i))
const box=$('textarea'), feed=$('#feed'), thread=$('article'), send=$('#send'), temp=$('[type=range]')
const mobile=matchMedia('(max-width:760px)')
const guest=location.hostname!=='127.0.0.1'
const apiHeaders={'X-MiniChat':'1'}
if(guest){
  if(/^#[a-f0-9]{48}$/.test(location.hash)){
    sessionStorage.invite=location.hash.slice(1)
    history.replaceState(null,'','/')
  }
  localStorage.visitor ||= crypto.randomUUID().replaceAll('-','')
  apiHeaders['X-Invite']=sessionStorage.invite||''
  apiHeaders['X-Visitor']=localStorage.visitor
}else{
  $('.profile').innerHTML='<b>Y</b><div>You<small>Personal profile</small></div>'
}
function fitScreen(){
  const view=window.visualViewport
  if(!view || view.scale!==1) return
  document.body.style.height=view.height+'px'
  document.body.classList.toggle('compact',view.height<480)
}
window.visualViewport?.addEventListener('resize',fitScreen)
fitScreen()
function fold(value){document.body.classList.toggle('fold',value)}
fold(mobile.matches)
mobile.onchange=()=>fold(mobile.matches)
$('.collapse').onclick=$('#shade').onclick=()=>fold(true)
$('.expand').onclick=()=>fold(false)
document.querySelectorAll('.settings,.model').forEach(el=>el.onclick=()=>$('#prefs').showModal())
document.querySelectorAll('.close').forEach(el=>el.onclick=()=>el.closest('dialog').close())
temp.value=localStorage.temperature || '0.7'
temp.oninput=()=>{localStorage.temperature=temp.value; $('output').value=temp.value}
temp.oninput()
const memory=$('#memory')
memory.checked=localStorage.chatMemory!=='off'
memory.onchange=()=>{localStorage.chatMemory=memory.checked?'on':'off'}

const dusk=$('#dusk'), motion=$('#motion')
const reduced=matchMedia('(prefers-reduced-motion: reduce)')
function applyMotion(){
  motion.checked=localStorage.motion===undefined ? !reduced.matches : localStorage.motion==='on'
  dusk.hidden=!motion.checked
}
motion.onchange=()=>{
  localStorage.motion=motion.checked?'on':'off'
  applyMotion()
}
reduced.onchange=applyMotion
applyMotion()
for(let n=0;n<48;n++){
  const light=document.createElement('span')
  light.style.left=Math.random()*100+'%'
  light.style.top=Math.random()*110+'%'
  light.style.setProperty('--size',(1+Math.random()*2.2)+'px')
  light.style.setProperty('--drift',(Math.random()*106-53)+'px')
  light.style.setProperty('--duration',(10+Math.random()*13)+'s')
  light.style.setProperty('--delay',-Math.random()*24+'s')
  dusk.append(light)
}
function resize(){
  box.style.height='auto'
  box.style.height=box.scrollHeight+'px'
}
box.oninput=()=>{
  if(!box.value.trim()) attached=false
  updateInternet()
  resize()
}
box.onkeydown=e=>{
  if(e.key==='Enter'&&!e.shiftKey&&!e.isComposing){
    e.preventDefault()
    if(!controller) $('form').requestSubmit()
  }
}
document.onkeydown=e=>{
  if(e.key==='Escape'&&mobile.matches&&!$('dialog[open]')) fold(true)
  if((e.metaKey||e.ctrlKey)&&e.key.toLowerCase()==='k'){
    e.preventDefault();fold(false);$('#filter').focus()
  }
}
document.querySelectorAll('.cards button').forEach(btn=>{
  btn.onclick=()=>{attached=false;box.value=btn.dataset.text;updateInternet();resize();box.focus()}
})
const internet=$('#internet')
let attached=false
function animePhotoQuery(text){
  const subject=s=>s.trim().toLowerCase().replace(/[.!?]+$/,'')
    .match(/^(?:(?:скинь|покажи|пришли|найди|show me|find)\s+)?(?:фото|картинку|изображение|портрет|(?:a )?(?:photo|picture|portrait) of)\s+(.+)$/u)?.[1]
  const name=subject(text)
  if(!name||/ из | from /.test(name)||!memory.checked||attached) return ''
  // Ищем только точное совпадение имени. Содержимое других чатов в сеть не уходит.
  const matches=text=>[name+' из аниме',name+' from anime'].includes(subject(text))
  const known=chats.some(([,title])=>matches(title))||
    Array.from(thread.querySelectorAll('.user')).some(node=>matches(node.textContent))
  return known?`Show me a photo of ${name} from anime`:''
}
function updateInternet(){
  const longText=!box.value.includes('https://') &&
    (box.value.trim().includes('\n')||new TextEncoder().encode(box.value.trim()).length>600)
  const localOnly=attached||longText
  const on=!localOnly && localStorage.webSearch!=='off'
  internet.disabled=localOnly||!!controller
  internet.setAttribute('aria-pressed',String(on))
  $('.note i').innerHTML=on?internet.querySelector('svg').outerHTML:icon('lock')
  $('.note span').textContent=on&&animePhotoQuery(box.value)?'Looking up an anime portrait':
    on?'Search when needed. Photos only when requested.':
    localOnly?'Web search is off for files and long messages.':'Web search is off.'
  if(guest) $('.note span').textContent='Chats are saved on the host Mac. '+(on?'Search when needed.':'Web search is off.')
  if(!$('#status').classList.contains('off')) $('#status').textContent=on?'Web auto':'Web off'
}
internet.onclick=()=>{
  localStorage.webSearch=internet.getAttribute('aria-pressed')==='true'?'off':'on'
  updateInternet()
  box.focus()
}
$('#attach').onclick=()=>$('#file').click()
$('#file').onchange=async e=>{
  const file=e.target.files[0]
  e.target.value=''
  if(!file) return
  if(file.size>100000) return alert('Choose a text file up to 100 KB.')
  const text=await file.text()
  if(text.includes('\0')) return alert('Select a text file.')
  attached=true
  box.value+=`\n${file.name}:\n${text}\n`
  updateInternet()
  resize();box.focus()
}

let id=crypto.randomUUID(), controller=null, chats=[], pendingDelete
updateInternet()
window.addEventListener('storage',e=>{if(e.key==='webSearch') updateInternet()})
async function api(url,options={}){
  const response=await fetch('/api/'+url,{...options,headers:{...apiHeaders,...options.headers}})
  if(response.status===409) throw Error('The model is busy. Please try again shortly.')
  if(response.status===403&&guest) throw Error('Open the full invitation link to join.')
  if(!response.ok) throw Error(`Server error (${response.status})`)
  return response
}
async function replyReader(body,signal){
  const headers=guest?{'X-Job':crypto.randomUUID()}:{}
  const response=await api('chat',{method:'POST',signal,headers,body})
  if(!guest) return response.body.getReader()
  let offset=0
  signal.addEventListener('abort',()=>{
    api('progress?stop=1&offset='+offset,{headers}).catch(()=>{})
  },{once:true})
  return {async read(){
    await new Promise(resolve=>setTimeout(resolve,450))
    const part=await api('progress?offset='+offset,{signal,headers})
    const value=new Uint8Array(await part.arrayBuffer())
    offset+=value.byteLength
    return {value,done:part.headers.get('X-Done')==='1'}
  }}
}
function renderList(){
  $('nav').replaceChildren()
  for(const [key,title] of chats){
    if(!title.toLowerCase().includes($('#filter').value.toLowerCase())) continue
    const row=document.createElement('div')
    if(key===id) row.className='active'
    row.innerHTML=`<button>${icon('chat')}<span></span></button><button title="Delete chat">${icon('trash')}</button>`
    row.querySelector('span').textContent=title
    row.firstChild.title=title
    row.firstChild.onclick=()=>openChat(key)
    row.lastChild.onclick=()=>{
      if(controller) return alert('Stop the response first.')
      pendingDelete=key;$('#remove').showModal()
    }
    $('nav').append(row)
  }
}
$('#filter').oninput=renderList
async function refresh(){
  try{
    chats=await (await api('chats')).json()
    renderList()
    $('#status').classList.remove('off');updateInternet()
  }catch{
    $('#status').classList.add('off');$('#status').textContent='Disconnected'
  }
}
$('#confirm').onclick=async()=>{
  $('#remove').close()
  try{
    await api('chat?id='+encodeURIComponent(pendingDelete),{method:'DELETE'})
    if(pendingDelete===id) openChat()
    await refresh()
  }catch{alert('Could not delete this chat.')}
}
function bottom(){feed.scrollTop=feed.scrollHeight}
function format(node,text){
  node.replaceChildren()
  // Текст модели не вставляется в HTML. Разрешаем только отдельные элементы разметки.
  for(const part of text.split(/(```[\s\S]*?```|`[^`\n]+`|\*\*[^*\n]+\*\*)/g)){
    const block=part.startsWith('```')&&part.endsWith('```')
    const bold=part.startsWith('**')&&part.endsWith('**')
    const inline=part.startsWith('`')&&part.endsWith('`')
    if(!inline&&!bold){node.append(part);continue}
    const el=document.createElement(block?'pre':bold?'strong':'code')
    el.textContent=block?part.slice(3,-3).replace(/^[\w+#.-]*\n/,''):bold?part.slice(2,-2):part.slice(1,-1)
    node.append(el)
  }
}
function message(role,text){
  const node=document.createElement('div')
  node.className='turn '+role
  node.textContent=text
  thread.append(node)
  return node
}
function renderSources(node,sources,answer=''){
  if(!sources.length) return
  const section=document.createElement('section')
  section.className='sources'
  function link(url){
    const a=document.createElement('a')
    a.href=url
    a.target='_blank'
    a.rel='noopener noreferrer'
    return a
  }
  const cited=new Set(Array.from(answer.matchAll(/\[(\d+)\]/g),m=>Number(m[1]))
    .filter(n=>n>0&&n<=sources.length))
  const gallery=document.createElement('div')
  gallery.className='gallery'
  for(const [index,s] of sources.entries()){
    if(cited.size&&!cited.has(index+1)) continue
    if(!s.image?.startsWith('data:image/')||!s.credit?.startsWith('https://')) continue
    const photo=link(s.credit),img=document.createElement('img'),caption=document.createElement('small')
    photo.className='photo'
    img.src=s.image;img.alt=s.title
    caption.textContent=s.title+(s.kind==='Wikipedia'?' · Credits and license ↗':' · '+s.kind+' ↗')
    photo.append(img,caption)
    gallery.append(photo)
  }
  if(gallery.childElementCount) section.append(gallery)
  const title=document.createElement('strong')
  title.textContent='Sources'
  section.append(title)
  const extra=document.createElement('details')
  const summary=document.createElement('summary')
  summary.textContent='More results'
  extra.append(summary)
  sources.forEach((s,i)=>{
    if(!s.url.startsWith('https://')) return
    const a=link(s.url),meta=document.createElement('small')
    a.textContent=`[${i+1}] ${s.title} ↗`
    meta.textContent=`${a.hostname} · ${s.kind}`+(s.date?' · '+new Date(s.date).toLocaleString('en'):'')
    a.append(meta)
    if(cited.size&&!cited.has(i+1)) extra.append(a)
    else section.append(a)
  })
  if(extra.children.length>1) section.append(extra)
  node.append(section)
}
function finish(node,text,question,sources=[]){
  format(node,text)
  const notice=sources.find(s=>s.notice)?.notice
  sources=sources.filter(s=>!s.notice)
  if(notice){
    const warning=document.createElement('p')
    warning.className='search-notice'
    warning.textContent=(notice==='empty'?'Web search found nothing.':'Web search is unavailable.')+
      ' This answer does not use current data.'
    node.prepend(warning)
  }
  if(sources.length) renderSources(node,sources,text)
  const visual=answerVisual(question,text)
  if(visual) node.append(visual)
  const copy=document.createElement('button')
  copy.className='copy';copy.title='Copy response';copy.innerHTML=icon('copy')
  copy.onclick=async()=>{
    await navigator.clipboard.writeText(text)
    copy.textContent='Copied'
    setTimeout(()=>copy.innerHTML=icon('copy'),1400)
  }
  node.append(copy)
}
async function openChat(key){
  if(controller) return alert('Stop the response first with ■.')
  if(mobile.matches) fold(true)
  attached=false
  id=key||crypto.randomUUID()
  thread.replaceChildren()
  $('#welcome').hidden=!!key
  box.value='';updateInternet();resize();renderList()
  if(!key){if(!mobile.matches) box.focus();return}
  try{
    const turns=await (await api('chat?id='+encodeURIComponent(key))).json()
    if(key!==id||thread.childElementCount) return
    for(const [q,a,sources] of turns){message('user',q);finish(message('bot',''),a,q,sources)}
    bottom()
  }catch{if(key===id) message('bot','Could not open chat history.')}
}
$('#new').onclick=()=>openChat()
$('form').onsubmit=async e=>{
  e.preventDefault()
  if(controller){controller.abort();return}
  const input=box.value.trim()
  if(!input) return
  if(mobile.matches) box.blur()
  updateInternet()
  const online=internet.getAttribute('aria-pressed')==='true',hadFile=attached
  const question=(online&&animePhotoQuery(input))||input
  attached=false
  internet.disabled=true
  controller=new AbortController()
  send.innerHTML=icon('stop');send.title='Stop response'
  $('#welcome').hidden=true
  box.value='';resize()
  message('user',question)
  const answer=message('bot','Thinking…')
  const progress=document.createElement('span')
  progress.textContent=answer.textContent
  answer.replaceChildren(progress)
  bottom()
  let text='',header='',sources=online?null:[]
  try{
    const reader=await replyReader(JSON.stringify({id,question,online,temp:Number(temp.value),memory:memory.checked}),controller.signal)
    const decoder=new TextDecoder()
    while(true){
      const {value,done}=await reader.read()
      let chunk=decoder.decode(value,{stream:!done})
      if(!sources){
        header+=chunk
        const end=header.indexOf('\n')
        if(end<0){
          if(done) throw Error(header.startsWith('\0')?header.slice(1):'Search data unavailable.')
          continue
        }
        sources=JSON.parse(header.slice(0,end))
        chunk=header.slice(end+1)
        header=''
      }
      text+=chunk
      if(done) break
      const follow=feed.scrollHeight-feed.scrollTop-feed.clientHeight<90
      progress.textContent=text.split('\0')[0]||(sources.some(s=>s.url)?'Reading sources…':'Thinking…')
      if(follow) bottom()
    }
    if(text.includes('\0')) throw Error(text.split('\0')[1])
    const follow=feed.scrollHeight-feed.scrollTop-feed.clientHeight<90
    finish(answer,text,question,sources)
    if(follow) bottom()
  }catch(err){
    if(controller.signal.aborted) answer.textContent=text+'\nResponse stopped.'
    else {
      answer.textContent=err instanceof TypeError?'Could not reach MiniChat.':err.message
      if(!box.value){box.value=input;attached=hadFile;resize()}
    }
  }finally{
    controller=null;updateInternet();send.innerHTML=icon('up');send.title='Send'
    refresh()
  }
}
if(guest&&!apiHeaders['X-Invite']){
  box.disabled=send.disabled=true
  $('#welcome h1').textContent='Open the full invitation link to join.'
  $('.cards').hidden=true
}else refresh()
