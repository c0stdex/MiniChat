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
function resize(){
  box.style.height='auto'
  box.style.height=box.scrollHeight+'px'
}
box.oninput=resize
box.onkeydown=e=>{
  if(e.key==='Enter'&&!e.shiftKey&&!e.isComposing){
    e.preventDefault()
    if(!controller) $('form').requestSubmit()
  }
}
document.onkeydown=e=>{
  if((e.metaKey||e.ctrlKey)&&e.key.toLowerCase()==='k'){
    e.preventDefault();fold(false);$('#filter').focus()
  }
}
document.querySelectorAll('.cards button').forEach(btn=>{
  btn.insertAdjacentHTML('beforeend',icon('arrow'))
  btn.lastChild.classList.add('arrow')
  btn.onclick=()=>{box.value=btn.dataset.text;resize();box.focus()}
})
$('#attach').onclick=()=>$('#file').click()
$('#file').onchange=async e=>{
  const file=e.target.files[0]
  e.target.value=''
  if(!file) return
  if(file.size>100000) return alert('Выбери текстовый файл до 100 КБ.')
  const text=await file.text()
  if(text.includes('\0')) return alert('Нужен текстовый файл.')
  box.value+=`\n${file.name}:\n${text}\n`
  resize();box.focus()
}

let id=crypto.randomUUID(), controller=null, chats=[], pendingDelete
async function api(url,options={}){
  const response=await fetch('/api/'+url,{...options,headers:{'X-MiniChat':'1'}})
  if(!response.ok) throw Error(`Ошибка сервера (${response.status})`)
  return response
}
function renderList(){
  $('nav').replaceChildren()
  for(const [key,title] of chats){
    if(!title.toLowerCase().includes($('#filter').value.toLowerCase())) continue
    const row=document.createElement('div')
    if(key===id) row.className='active'
    row.innerHTML=`<button>${icon('chat')}<span></span></button><button title="Удалить чат">${icon('trash')}</button>`
    row.querySelector('span').textContent=title
    row.firstChild.title=title
    row.firstChild.onclick=()=>openChat(key)
    row.lastChild.onclick=()=>{
      if(controller) return alert('Сначала останови ответ.')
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
    $('#status').classList.remove('off');$('#status').textContent='Локально'
  }catch{
    $('#status').classList.add('off');$('#status').textContent='Нет связи'
  }
}
$('#confirm').onclick=async()=>{
  $('#remove').close()
  try{
    await api('chat?id='+encodeURIComponent(pendingDelete),{method:'DELETE'})
    if(pendingDelete===id) openChat()
    await refresh()
  }catch{alert('Не удалось удалить чат. Проверь запуск MiniChat.')}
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
function finish(node,text){
  format(node,text)
  const copy=document.createElement('button')
  copy.className='copy';copy.title='Копировать ответ';copy.innerHTML=icon('copy')
  copy.onclick=async()=>{
    await navigator.clipboard.writeText(text)
    copy.textContent='Скопировано'
    setTimeout(()=>copy.innerHTML=icon('copy'),1400)
  }
  node.append(copy)
}
async function openChat(key){
  if(controller) return alert('Сначала останови ответ кнопкой ■.')
  if(mobile.matches) fold(true)
  id=key||crypto.randomUUID()
  thread.replaceChildren()
  $('#welcome').hidden=!!key
  box.value='';resize();renderList()
  if(!key){box.focus();return}
  try{
    const turns=await (await api('chat?id='+encodeURIComponent(key))).json()
    if(key!==id||thread.childElementCount) return
    for(const [q,a] of turns){message('user',q);finish(message('bot',''),a)}
    bottom()
  }catch{if(key===id) message('bot','Не удалось открыть историю. Запусти MiniChat в CLion.')}
}
$('#new').onclick=()=>openChat()
$('form').onsubmit=async e=>{
  e.preventDefault()
  if(controller){controller.abort();return}
  const question=box.value.trim()
  if(!question) return
  controller=new AbortController()
  send.innerHTML=icon('stop');send.title='Остановить ответ'
  $('#welcome').hidden=true
  box.value='';resize()
  message('user',question)
  const answer=message('bot','Думаю…')
  bottom()
  let text=''
  try{
    const response=await api('chat',{method:'POST',signal:controller.signal,
      body:JSON.stringify({id,question,temp:Number(temp.value)})})
    const reader=response.body.getReader(), decoder=new TextDecoder()
    while(true){
      const {value,done}=await reader.read()
      text+=decoder.decode(value,{stream:!done})
      if(done) break
      const follow=feed.scrollHeight-feed.scrollTop-feed.clientHeight<90
      answer.textContent=text.split('\0')[0]
      if(follow) bottom()
    }
    if(text.includes('\0')) throw Error(text.split('\0')[1])
    finish(answer,text)
  }catch(err){
    if(controller.signal.aborted) answer.textContent=text+'\nОтвет остановлен.'
    else {
      answer.textContent=err instanceof TypeError?'Нет связи с MiniChat. Запусти его в CLion.':err.message
      if(!box.value){box.value=question;resize()}
    }
  }finally{
    controller=null;send.innerHTML=icon('up');send.title='Отправить'
    refresh()
  }
}
refresh()

// Световая волна из тонких пересекающихся линий и точек.
const canvas=$('canvas')
new ResizeObserver(()=>{
  const w=canvas.clientWidth,h=canvas.clientHeight
  if(!w||!h) return
  const scale=devicePixelRatio
  canvas.width=w*scale;canvas.height=h*scale
  const ctx=canvas.getContext('2d')
  ctx.scale(w*scale/800,h*scale/210)
  const glow=ctx.createRadialGradient(400,110,0,400,110,370)
  glow.addColorStop(0,'#8051ff40');glow.addColorStop(1,'#4923c000')
  ctx.save();ctx.translate(0,70);ctx.scale(1,.36);ctx.fillStyle=glow;ctx.fillRect(0,-200,800,600);ctx.restore()
  ctx.globalCompositeOperation='lighter'
  const line=ctx.createLinearGradient(0,0,800,0)
  ;['#5740ff00','#6856ff55','#936eff','#ebaeff','#9965ff','#ba76ff66','#be53ff00'].forEach((c,i)=>line.addColorStop(i/6,c))
  ctx.strokeStyle=line;ctx.fillStyle=line
  let seed=94
  const rand=()=> (seed=seed*16807%2147483647)/2147483647
  for(let j=0;j<90;j++){
    const t=j/89
    ctx.beginPath()
    for(let x=0;x<=800;x+=2){
      const u=(x-400)/400, envelope=Math.exp(-4.3*u*u)
      const y=108+envelope*(53*Math.sin(10*u+3*t-1.6)+23*Math.sin(5*u-5*t+1)+28*(t-.5))+9*Math.sin(16*u-t)
      ctx.lineTo(x,y)
      if(rand()<.055){
        ctx.globalAlpha=rand()*.65
        const r=rand()*1.5
        ctx.fillRect(x,y+(rand()-.5)*95,r,r)
      }
    }
    ctx.lineWidth=j%9===0?1.35:.65
    ctx.globalAlpha=j%9===0?.37:.14
    ctx.stroke()
  }
}).observe(canvas)
