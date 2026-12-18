// Вся игра работает в браузере. В закрытом окне кадры не вычисляются.
(()=>{
  const game=document.querySelector('#flight')
  const get=selector=>game.querySelector(selector)
  const canvas=get('canvas'), ctx=canvas.getContext('2d')
  ctx.scale(2,2)
  const start=get('#launch'), pause=get('#pause'), brief=get('#brief')
  const keys=new Set()
  let state, frame, last, ship, target, score, lives, time, shield, next, objects, sparks
  let best=Number(localStorage.flightBest)||0
  const stars=Array.from({length:160},()=>[Math.random()*500,Math.random()*480,Math.random()*1.7+.3])
  const sky=ctx.createLinearGradient(0,0,0,480)
  sky.addColorStop(0,'#090721');sky.addColorStop(.67,'#342068');sky.addColorStop(1,'#a24ea4')

  function stats(){
    best=Math.max(score,best)
    if(best>Number(localStorage.flightBest||0)) localStorage.flightBest=best
    get('#score').textContent=score
    get('#best').textContent=best
    get('#lives').textContent='♥'.repeat(lives)+'♡'.repeat(3-lives)
  }
  function reset(){
    ship=target=250
    score=time=shield=next=0
    lives=3
    objects=[];sparks=[]
    stats()
  }
  function show(mode){
    state=mode
    keys.clear()
    cancelAnimationFrame(frame)
    brief.hidden=mode==='play'
    pause.disabled=mode!=='play'
    if(mode==='play'){
      last=performance.now()
      frame=requestAnimationFrame(loop)
      return
    }
    const [title,description,label]={
      ready:['Готов к полёту?','Собирай голубые кристаллы и уклоняйся от красных метеоритов. У тебя три жизни.','Играть'],
      paused:['Пауза','Твой счёт: '+score,'Продолжить'],
      over:['Полёт завершён','Счёт: '+score+' · Рекорд: '+best,'Ещё раз']
    }[mode]
    get('h2').textContent=title
    get('p').textContent=description
    start.textContent=label
    start.focus({preventScroll:true})
  }
  function polygon(fill,points){
    ctx.fillStyle=fill
    ctx.beginPath()
    for(const [x,y] of points) ctx.lineTo(x,y)
    ctx.closePath();ctx.fill()
  }
  function draw(){
    ctx.fillStyle=sky;ctx.fillRect(0,0,500,480)
    ctx.fillStyle='#efeaff'
    for(const [x,y,r] of stars) ctx.fillRect(x,(y+time*r*26)%480,r,r)
    ctx.save()
    ctx.translate(390,85);ctx.rotate(-.33)
    const planet=ctx.createLinearGradient(0,-48,0,48)
    planet.addColorStop(0,'#b087f9');planet.addColorStop(1,'#31135b')
    ctx.fillStyle=planet;ctx.beginPath();ctx.arc(0,0,48,0,Math.PI*2);ctx.fill()
    ctx.strokeStyle='#e6acff99';ctx.lineWidth=5
    ctx.beginPath();ctx.ellipse(0,0,78,13,0,-.96,Math.PI+.96);ctx.stroke()
    ctx.restore()
    for(let i=0;i<2;i++){
      const ridge=[[0,480]]
      for(let x=0;x<=500;x+=10) ridge.push([x,422+i*33+21*Math.sin(x*.035+i)+8*Math.cos(x*.13)+7*Math.sin(x*.31)])
      polygon(i?'#100c2b':'#271541',[...ridge,[500,480]])
    }
    for(const obj of objects){
      ctx.save();ctx.translate(obj.x,obj.y)
      ctx.shadowBlur=22
      if(obj.gem){
        ctx.shadowColor='#36ffff'
        polygon('#4bf4ff',[[0,-15],[11,0],[0,15],[-11,0]])
        polygon('#fff',[[0,-11],[0,2],[-8,0]])
        polygon('#188bd4',[[0,2],[9,0],[0,13]])
      }else{
        ctx.shadowColor='#ff315d'
        polygon('#ff356855',[[-13,0],[0,-44],[13,0]])
        ctx.rotate(time*2+obj.x)
        polygon('#ff566e',[[-16,-3],[-9,-15],[6,-17],[17,-3],[10,14],[-7,16]])
        polygon('#842545',[[-11,-2],[-6,-11],[4,-12],[12,-2],[6,9],[-6,11]])
        polygon('#ff9474',[[-9,-5],[2,-9],[0,-4]])
      }
      ctx.restore()
    }
    for(const p of sparks){
      ctx.fillStyle=p.color;ctx.fillRect(p.x,p.y,p.life*10,p.life*10)
    }
    ctx.save();ctx.translate(ship,407)
    if(shield>0) ctx.globalAlpha=.55+.4*Math.sin(time*28)
    ctx.shadowColor='#8c64ff';ctx.shadowBlur=20
    polygon('#67dbff',[[-7,11],[0,36+5*Math.sin(time*45)],[7,11]])
    polygon('#ae8fff',[[0,-24],[-23,18],[0,11],[23,18]])
    polygon('#faf5ff',[[0,-24],[-9,14],[9,14]])
    polygon('#423978',[[0,-11],[-5,5],[5,5]])
    ctx.restore()
  }
  function loop(now){
    const dt=Math.min(.05,(now-last)/1000)
    last=now;time+=dt;shield-=dt;next-=dt
    const direction=Number(keys.has('ArrowRight')||keys.has('KeyD'))-Number(keys.has('ArrowLeft')||keys.has('KeyA'))
    if(direction) target=ship+direction*dt*380
    target=Math.max(24,Math.min(476,target))
    ship+=Math.max(-dt*620,Math.min(dt*620,target-ship))
    if(next<=0){
      objects.push({x:time<.1?250:30+Math.random()*440,y:-20,gem:time<.1||Math.random()<.42})
      next=Math.max(.31,.77-time*.009)
    }
    objects=objects.filter(obj=>{
      obj.y+=dt*Math.min(420,165+time*4)
      if(Math.hypot(obj.x-ship,obj.y-407)>(obj.gem?29:26)) return obj.y<530
      if(obj.gem) score+=10
      else if(shield<=0){lives--;shield=1.3}
      for(let i=0;i<15;i++) sparks.push({x:obj.x,y:obj.y,dx:Math.random()*250-125,dy:Math.random()*250-125,life:.42,color:obj.gem?'#77ffff':'#ff8294'})
      stats()
      return false
    })
    sparks=sparks.filter(p=>{p.x+=p.dx*dt;p.y+=p.dy*dt;p.life-=dt;return p.life>0})
    draw()
    if(lives===0) show('over')
    else frame=requestAnimationFrame(loop)
  }
  document.querySelector('#arcade').onclick=()=>{
    game.showModal();reset();draw();show('ready')
  }
  start.onclick=()=>{if(state==='over') reset();show('play')}
  pause.onclick=()=>show('paused')
  game.onclose=()=>{cancelAnimationFrame(frame);state='closed';keys.clear()}
  window.addEventListener('blur',()=>{if(state==='play') show('paused')})
  document.addEventListener('visibilitychange',()=>{if(document.hidden&&state==='play') show('paused')})
  document.addEventListener('keydown',e=>{
    if(!game.open) return
    if(e.code==='Space'||e.key===' '||e.key==='Space'){
      e.preventDefault()
      if(!e.repeat) state==='play'?show('paused'):start.click()
    }else if(['ArrowLeft','ArrowRight','KeyA','KeyD'].includes(e.code||e.key)){
      e.preventDefault();keys.add(e.code||e.key)
    }
  })
  document.addEventListener('keyup',e=>keys.delete(e.code||e.key))
  canvas.onpointermove=canvas.onpointerdown=e=>{
    const rect=canvas.getBoundingClientRect()
    target=(e.clientX-rect.left)*500/rect.width
  }
})()
