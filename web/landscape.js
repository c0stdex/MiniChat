// Неподвижную часть гравюры рисуем один раз, с одинаковым зерном при каждом открытии.
(()=>{
  const lake=document.querySelector('#welcome canvas')
  lake.width=1800
  lake.height=550
  const pen=lake.getContext('2d')
  pen.scale(2,2)
  let seed=341
  const random=()=> (seed=seed*16807%2147483647)/2147483647
  const jitter=n=>(random()-.5)*n
  function shape(color,points){
    pen.fillStyle=color
    pen.beginPath()
    for(const [x,y] of points) pen.lineTo(x,y)
    pen.closePath();pen.fill()
  }
  function ridge(a,b,noise){
    const [x,y]=a,[u,v]=b
    if(Math.hypot(u-x,v-y)<2) return [a]
    const mid=[(x+u)/2+jitter(noise*.35),(v+y)/2+jitter(noise)]
    return [...ridge(a,mid,noise*.63),...ridge(mid,b,noise*.63)]
  }
  function rock(color,points,noise=12){
    shape(color,points.flatMap((p,i)=>ridge(p,points[(i+1)%points.length],noise)))
  }
  function pine(x,y,h,color){
    const lean=jitter(h*.06)
    shape(color,[[x-h*.012,y],[x+lean,y-h],[x+h*.012,y]])
    for(let s=1;s<=18;s++){
      const top=y-h+s*h*.044, base=x+lean*(1-s/20)
      for(const side of [-1,1]){
        const w=side*h*(.012+s*.008)*(.53+random()*.65)
        const branch=[[base,top-h*.09]]
        for(let i=1;i<=9;i++) branch.push([base+w*i/9,top+h*(i*.009+jitter(.058))])
        branch.push([base,top+h*.065])
        shape(color,branch)
      }
    }
  }
  const ink='#071511'
  const sunset=pen.createRadialGradient(543,97,35,543,97,220)
  sunset.addColorStop(0,'#e795493d')
  sunset.addColorStop(1,'#e7954900')
  pen.fillStyle=sunset;pen.fillRect(0,0,900,182)
  const mist=pen.createLinearGradient(0,0,0,58)
  mist.addColorStop(0,'transparent')
  mist.addColorStop(1,'#000')
  pen.globalCompositeOperation='destination-in'
  pen.fillStyle=mist;pen.fillRect(0,0,900,182)
  pen.globalCompositeOperation='source-over'
  pen.fillStyle='#e6ac6f'
  pen.beginPath();pen.arc(543,88,52,0,Math.PI*2);pen.fill()
  // Дальний перевал и заснеженные склоны.
  rock('#897b62',[[138,174],[281,109],[370,115],[427,82],[451,92],[482,71],[539,114],[575,103],[627,124],[715,110],[816,177]])
  rock('#63786a',[[92,170],[180,121],[205,132],[260,93],[285,99],[353,38],[413,103],[429,99],[484,137],[554,161],[555,183],[175,180]])
  rock('#435e53',[[139,169],[260,93],[235,137],[320,73],[353,38],[342,89],[364,82],[322,144],[370,126],[410,161]])
  rock('#c4b598',[[255,111],[318,68],[353,38],[403,95],[363,71],[378,98],[348,73],[338,94],[341,65],[317,90],[323,77],[296,103],[302,91]],8)
  rock('#756f57',[[389,172],[506,144],[556,117],[573,120],[642,79],[682,110],[698,101],[796,163],[799,181]])
  rock('#465d50',[[455,168],[575,131],[642,79],[608,129],[674,105],[652,134],[709,123],[783,158],[754,177]])
  rock('#ccad86',[[593,109],[642,79],[678,109],[643,92],[657,109],[633,94],[612,117],[620,99]],6)
  // Хвойные берега с постепенно меняющимся масштабом.
  function shore(points,color,height){
    const outline=points.slice(1).flatMap((point,i)=>ridge(points[i],point,7))
    shape(color,[...outline,points.at(-1),[points[0][0],points.at(-1)[1]]])
    for(const [x,y] of outline) pine(x,y+3,height*(.15+random()))
  }
  shore([[98,176],[163,129],[215,142],[251,135],[319,159],[408,178],[490,184]],'#355245',12)
  shore([[438,184],[550,163],[598,160],[679,131],[741,142],[779,125],[820,183]],'#304d42',13)
  pen.clearRect(0,182,900,93)
  for(let n=0;n<570;n++){
    const d=random(),x=445+jitter(790-420*d),y=183+d*d*79
    pen.globalAlpha=(1-d*.8)*random()*.75
    pen.fillStyle=Math.abs(x-543)<30+d*24?'#e79258':'#5f9388'
    pen.fillRect(x,y,random()*72,.45+random()*1.6)
  }
  pen.globalAlpha=1
  shore([[46,197],[137,160],[220,161],[278,180],[340,192],[395,198]],'#2f5c50',21)
  shore([[585,204],[680,186],[742,161],[791,172],[859,201]],'#224f45',26)
  shore([[46,213],[117,185],[195,197],[266,217]],ink,17)
  for(const [x,y,h] of [[89,202,59],[111,198,98],[132,199,78],[157,199,134],[177,203,87],[193,206,57],[207,207,66],[230,211,38],[699,197,47],[722,193,78],[742,193,51],[766,192,109],[792,197,77],[811,197,62],[825,201,37]]) pine(x,y,h,ink)
  for(let i=0;i<165;i++){
    const left=i%2===0
    pen.fillStyle=random()>.4?ink:'#60816c'
    pen.fillRect((left?160:723)+jitter(247),(left?218:205)+random()**3*16,random()*45,random()*1.8)
  }
  // Неровный край и матовая текстура печати.
  const image=pen.getImageData(0,0,lake.width,lake.height)
  for(let i=0;i<image.data.length;i+=4){
    if(!image.data[i+3]) continue
    const x=(i/4%lake.width)/2
    const edge=Math.min(1,(Math.min(x,900-x)+jitter(14))/100)
    const grain=jitter(40)
    for(let j=0;j<3;j++) image.data[i+j]+=grain
    image.data[i+3]*=edge*(random()<.04?.4:1)
  }
  const scene=document.createElement('canvas')
  scene.width=lake.width
  scene.height=lake.height
  scene.getContext('2d').putImageData(image,0,0)
  const reflections=Array.from({length:20},()=>[jitter(24),random()*18,3+random()*15])
  const flock=[[0,42,10],[29,29,8],[52,47,7],[-25,24,6],[170,43,7],[191,31,5]]

  function water(t){
    // Сдвигаем тонкие полоски отражений, оставляя берега неподвижными.
    for(let y=184;y<264;y+=2){
      const left=y<200?396:y<220?300:200
      const width=900-left*2
      const shift=2.3*Math.sin(y*.62+t*2)+1.6*Math.sin(y*.24-t*1.5)
      pen.drawImage(scene,(left+shift)*2,y*2,width*2,4,left,y,width,2)
    }
    pen.fillStyle='#ffbf76'
    for(let i=0;i<24;i++){
      const wave=t*2.1+i*3.7
      pen.globalAlpha=.22+.2*Math.sin(wave)
      pen.fillRect(537+Math.sin(i*7)*29+5*Math.sin(wave),186+i*2.4,9+7*Math.cos(wave),1)
    }
    pen.globalAlpha=1
  }

  function boat(t){
    const x=450+84*Math.sin(t*.14+.35)
    const y=222+1.6*Math.sin(t*2.2)+.55*Math.cos(t*3.5)
    pen.save()
    pen.translate(x,y)
    pen.rotate(.045*Math.sin(t*1.9))
    shape(ink,[[-22,-2],[22,-2],[14,4],[-13,4]])
    pen.fillStyle=ink;pen.fillRect(-1,-45,1.3,45)
    shape('#cf572b',[[-3,-41],[-3,-5],[-23,-5]])
    shape('#ea8e4a',[[2,-34],[19,-5],[2,-5]])
    pen.restore()
    reflections.forEach(([offset,depth,width],i)=>{
      const wave=depth*.8+t*2.8
      pen.fillStyle=i%3?'#e98b52':'#76a18c'
      pen.globalAlpha=(1-depth/24)*(.68+.3*Math.cos(wave))
      pen.fillRect(x+offset-width/2+4*Math.sin(wave),y+6+depth,width,1.3)
    })
    pen.globalAlpha=1
  }

  function birds(t){
    flock.forEach(([offset,height,size],i)=>{
      const x=90+((t*13+323+offset)%720)
      const y=height+6*Math.sin(t*.68+i)+3*Math.sin(t*1.2)
      const wing=size*(.32+.46*Math.sin(t*(3.4+i*.21)+i))
      pen.globalAlpha=Math.min(1,(x-90)/100,(810-x)/100)
      pen.strokeStyle=x>490&&x<596&&y>35?'#583c28':'#debb8c'
      pen.lineWidth=1.7
      pen.beginPath()
      pen.moveTo(x-size,y-wing)
      pen.quadraticCurveTo(x-size*.32,y-3,x,y+2)
      pen.quadraticCurveTo(x+size*.35,y-3,x+size,y-wing-1)
      pen.stroke()
    })
    pen.globalAlpha=1
  }

  function paint(time){
    pen.clearRect(0,0,900,275)
    pen.drawImage(scene,0,0,900,275)
    water(time)
    boat(time)
    birds(time)
  }

  // 24 кадра в секунду. В чате, меню игры и фоновой вкладке цикл не нужен.
  const dusk=document.querySelector('#dusk')
  let frame,last,time=0
  function animate(now){
    if(now-last>=1000/24){
      time+=Math.min(now-last,100)/1000
      last=now
      paint(time)
    }
    frame=requestAnimationFrame(animate)
  }
  function sync(){
    cancelAnimationFrame(frame)
    if(dusk.hidden||lake.parentElement.hidden||document.hidden||document.querySelector('dialog[open]')) return
    last=performance.now()
    frame=requestAnimationFrame(animate)
  }
  const observer=new MutationObserver(sync)
  for(const element of [dusk,lake.parentElement,...document.querySelectorAll('dialog')]){
    observer.observe(element,{attributeFilter:['hidden','open']})
  }
  document.addEventListener('visibilitychange',sync)
  paint(0)
  sync()
})()
