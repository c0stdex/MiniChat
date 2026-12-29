// Локальный атлас. Из текста выбираем только тему и вариант готовой схемы.
// Ни HTML, ни SVG из ответа модели не выполняются.
const answerVisual=(()=>{
  const gold='#f5b972', cream='#f7e9ca', mint='#91d9bb', ink='#102721'
  const rect=(x,y,w,h,fill,r=0)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}"/>`
  const dot=(x,y,r,fill)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}"/>`
  const line=(d,color=cream,width=1.6)=>`<path d="${d}" fill="none" stroke="${color}" stroke-width="${width}" stroke-linecap="round" stroke-linejoin="round"/>`
  const label=(x,y,text,size=15,color=cream)=>`<text x="${x}" y="${y}" text-anchor="middle" fill="${color}" font-family="system-ui,sans-serif" font-size="${size}" font-weight="550">${text}</text>`
  const repeat=(n,draw)=>Array.from({length:n},(_,i)=>draw(i)).join('')
  const player=(x,y,color=cream)=>dot(x,y+2,10,'#09201866')+dot(x,y,9,ink)+dot(x,y,7,color)
  const ring=(x,y,r,color=cream)=>`<circle cx="${x}" cy="${y}" r="${r}" stroke="${color}" fill="none" stroke-width="1.6"/>`
  const field=(color,marks)=>rect(0,0,480,260,color)+marks

  function football(formation){
    const rows=formation.split('-').map(Number)
    const stripes=repeat(5,i=>rect(40+i*80,14,40,232,'#ffffff08'))
    const half=line('M40 77H105V183H40 M40 104H62V156H40 M105 112Q121 130 105 148 M40 115H31V145H40')+dot(82,130,2,cream)
    const players=rows.map((n,i)=>repeat(n,j=>player(128+i*245/(rows.length-1),31+(j+.5)*198/n))).join('')
    return field('#28634c',stripes+line('M40 14H440V246H40Z M240 14V246')+half+
      `<g transform="translate(480 0) scale(-1 1)">${half}</g>`+ring(240,130,31)+dot(240,130,2,cream)+
      player(60,130,gold)+players+line('M348 231H399M390 225L399 231L390 237',gold,2))
  }
  function basketball(mode){
    const [x,y,points]=[[132,77,2],[193,130,3],[129,130,1]][mode]
    const half=line('M50 40H89A92 92 0 0 1 89 220H50 M50 97H129V163H50 M66 119V141 M66 130H68')+
      ring(129,130,24)+ring(72,130,4,cream)
    return field('#825538',repeat(13,i=>rect(0,i*20,480,10,'#fff2c009'))+
      rect(50,28,380,204,'#cf986623')+line('M50 28H430V232H50Z M240 28V232')+ring(240,130,24)+
      half+`<g transform="translate(480 0) scale(-1 1)">${half}</g>`+
      `<path d="M${x} ${y} L72 130" stroke="${cream}" stroke-width="2" stroke-dasharray="4 5"/>`+
      dot(x,y,16,ink)+label(x,y+6,points,17,gold))
  }
  function tennis(doubles){
    return field('#24554a',rect(48,42,384,176,'#245677')+
      rect(48,doubles?42:64,384,doubles?176:132,'#68c4e150')+
      line('M48 42H432V218H48Z M48 64H432 M48 196H432 M137 64V196 M343 64V196 M137 130H343')+
      line('M240 33V227',ink,6)+line('M240 33V227',cream,2)+
      (doubles?player(36,84)+player(183,167)+player(444,172,gold)+player(300,93,gold):
        player(36,137)+player(444,102,gold)))
  }
  function volleyball(after){
    const points=[[74,193],[171,193],[171,130],[171,67],[74,67],[74,130]]
    const team=repeat(6,i=>{
      const [x,y]=points[i]
      const number=(i+(after?1:0))%6+1
      return dot(x,y,15,number===1?gold:cream)+label(x,y+5,number,15,ink)
    })
    return field('#206263',rect(42,31,396,198,'#b76c43')+
      line('M42 31H438V229H42Z M174 31V229 M306 31V229')+
      line('M240 23V237',ink,7)+line('M240 23V237',cream,2)+
      `<g transform="translate(-18 0)">${team}</g>`+
      line('M85 67H123L116 61M123 67L116 73M123 193H85L92 187M85 193L92 199',cream,2)+
      label(342,125,'Opponent')+label(342,146,'9 × 9 m',13))
  }
  function hockey(mode){
    const red='#b54440',blue='#3975a2'
    const rink=rect(30,26,420,208,'#c7ddd9',58)
    const team=player(78,130,gold)+player(123,85)+player(123,175)+
      player(211,130)+player(202,60)+player(202,200)
    return field('#193c3d',rink+line('M240 26V234 M65 32V228 M415 32V228',red,2)+
      line('M173 26V234 M307 26V234',blue,4)+ring(240,130,32,blue)+dot(240,130,4,blue)+
      repeat(4,i=>ring(i<2?108:372,i%2?175:85,28,red)+dot(i<2?108:372,i%2?175:85,3,red))+
      line('M65 120H53V140H65Z M415 120H427V140H415Z',red,3)+
      (mode?team:label(108,135,'Defense',14,ink)+label(240,135,'Neutral',14,ink)+label(372,135,'Attack',14,ink)))
  }
  function guitar(chord){
    const frets={Am:'x02210',C:'x32010',G:'320003',Em:'022000',D:'xx0232'}[chord]
    return field('#19342d',label(87,134,chord,40,gold)+
      line('M177 53H372',cream,5)+repeat(4,i=>line(`M177 ${95+i*42}h195`,'#9bafa2'))+
      repeat(6,i=>{
        const x=177+39*i, fret=frets[i]
        return line(`M${x} 53V221`,cream,2.4-i*.27)+label(x,243,'EADGBE'[i],14)+
          (fret==='x'?label(x,37,'×',20,gold):fret==='0'?ring(x,31,6,mint):dot(x,32+42*Number(fret),11,gold))
      }))
  }
  function solar(outer){
    const names=outer?['Jupiter','Saturn','Uranus','Neptune']:['Mercury','Venus','Earth','Mars']
    const sizes=outer?[48,34,21,20]:[13,30,32,17]
    const colors=outer?['#cb9c74','#debb87','#86c7cb','#5289da']:['#b09f8b','#e6b869','#5087b2','#c77754']
    return field('#0c1c22',repeat(70,i=>dot(i*67%480,(i*i*31+41)%260,.9,'#e1ead855'))+
      repeat(4,i=>{
        const x=60+120*i,r=sizes[i]
        let detail=''
        if(outer&&i===1) detail=`<ellipse cx="${x}" cy="120" rx="54" ry="10" transform="rotate(-18 ${x} 120)" fill="none" stroke="#ead1a2" stroke-width="5"/>`
        if(!outer&&i===2) detail=`<path d="M280 99l25-6 10 14-13 12 10 9-14 17-8-20-15-9Z" fill="#92bb87"/>`
        if(outer&&i===0) detail=line('M21 98Q55 109 99 98 M18 133Q59 144 102 133','#966349',7)
        return label(x,39,i+(outer?5:1),13,gold)+dot(x,120,r,colors[i])+detail+label(x,215,names[i])
      }))
  }

  const atlas=[
    [/футбол(?!к)|soccer|football/,'Soccer · Formation', ['4-3-3','4-4-2','3-5-2'],
      (_,v)=>football(v),['Gold marks the keeper. Numbers count defenders, midfielders and forwards.']],
    [/баскетбол|basketball/,'Basketball · Scoring',['2 points','3 points','Free throw'],
      basketball,['A shot from inside or on the arc earns two points.','A shot from beyond the arc earns three points.','Each successful free throw earns one point.']],
    [/теннис|tennis/,'Tennis · Court lines',['Singles','Doubles'],
      tennis,['The inner sidelines mark a width of 8.23 m.','The alleys extend the width to 10.97 m. Serve diagonally into the service box.']],
    [/волейбол|volleyball/,'Volleyball · Rotation',['Before','After'],
      volleyball,['Player 1 is at back right when facing the net.','When the team wins the serve, everyone rotates clockwise. Player 2 now serves.']],
    [/хокке|hockey/,'Hockey · Rink',['Zones','Lineup'],
      hockey,['Blue lines separate three zones. The team attacks to the right.','A full lineup: one goalie, two defenders and three forwards.']],
    [/гитар|guitar/,'Guitar · Open chords',['Am','C','G','Em','D'],
      (_,v)=>guitar(v),['Strings run thick to thin. Dots mark frets, ○ means open and × means skip.']],
    [/солнечн\p{L}* систем|планет|меркури|венер[аыуе]|марс(?=[аеуом]|\P{L}|$)|юпитер|сатурн|нептун|solar system/u,'Solar system',['Inner planets','Outer planets'],
      solar,['Planets in order from the Sun. Sizes and distances are not to scale.']]
  ]

  // Для сопоставимых чисел из ответа строим диаграмму, даже если темы нет в атласе.
  function chart(text){
    const rows=[]
    for(const line of text.split('\n')){
      const m=line.replaceAll('**','').match(/^\s*[-•*]\s+([^:\n]{1,36}):\s*(\d{1,9}(?:[.,]\d+)?)\s*(%|км\/ч|км|см|мм|м|кг|г|с|мин|ч|ккал|мл|л)\.?\s*$/i)
      if(m) rows.push([m[1],Number(m[2].replace(',','.')),m[3].toLowerCase()])
    }
    if(rows.length<2||rows.length>10||rows.some(r=>r[2]!==rows[0][2])) return
    const max=Math.max(...rows.map(r=>r[1]))
    if(!max) return
    const box=document.createElement('div')
    box.className='bars'
    for(const [name,value,unit] of rows){
      const row=document.createElement('div'),number=document.createElement('b'),bar=document.createElement('span')
      number.textContent=value.toLocaleString('ru')+' '+unit
      row.append(name,number)
      bar.style.width=100*value/max+'%'
      box.append(row,bar)
    }
    return box
  }

  return function answerVisual(question,answer){
    const plain=answer.replace(/```[\s\S]*?```/g,'')
    const q=question.toLowerCase(),a=plain.toLowerCase()
    if(/без (картинок|иллюстраций|схем)|только текст|text only|no (images|diagrams)/.test(q)) return
    if(!/схем|диаграмм|иллюстраци|нарисуй|diagram|chart|illustrat|visuali[sz]e/.test(q)) return
    const figure=document.createElement('details'),title=document.createElement('summary')
    figure.className='visual'
    figure.open=true
    figure.append(title)
    const bars=chart(plain)
    if(bars){
      title.textContent='Comparison from this answer'
      figure.append(bars)
      return figure
    }
    const topic=q+' '+a.slice(0,450)
    if(/настольн\p{L}* теннис|американск\p{L}* футбол|мини-футбол|пляжн\p{L}* волейбол|хокке\p{L}* (на траве|с мячом)/u.test(q)) return
    const match=atlas.find(([pattern])=>pattern.test(q)) ||
      atlas.find(([pattern])=>pattern.test(a.slice(0,350))&&
        (/спорт|покажи|схем|аккорд|площадк|расстанов|игрок|правил/.test(q)||pattern.test(a.slice(0,45))))
    if(!match) return
    const [,name,variants,draw,captions]=match
    title.textContent=name
    const stage=document.createElement('div'),controls=document.createElement('div'),caption=document.createElement('p')
    controls.className='variants'
    caption.setAttribute('aria-live','polite')
    function select(i){
      // Здесь только числа и подписи из локального атласа.
      stage.innerHTML=`<svg class="diagram" viewBox="0 0 480 260" role="img" aria-label="${name}: ${variants[i]}">${draw(i,variants[i])}</svg>`
      caption.textContent=captions[i]||captions[0]
      Array.from(controls.children).forEach((button,j)=>button.setAttribute('aria-pressed',String(i===j)))
    }
    variants.forEach((v,i)=>{
      const button=document.createElement('button')
      button.textContent=v
      button.onclick=()=>select(i)
      controls.append(button)
    })
    figure.append(stage,controls,caption)
    // Предпочитаем вариант из вопроса, даже если в ответе упомянуты и другие.
    const findVariant=text=>variants.findIndex(v=>new RegExp(`(^|[^a-z0-9])${v.toLowerCase()}([^a-z0-9]|$)`).test(text))
    let initial=findVariant(q)
    if(initial<0) initial=findVariant(topic)
    if(draw===solar&&/юпитер|сатурн|уран|нептун/.test(q)) initial=1
    if(draw===basketball&&/тр[её]хочк|три очка/.test(q)) initial=1
    if(draw===basketball&&/штрафн/.test(q)) initial=2
    if(draw===tennis&&/парн/.test(q)) initial=1
    select(Math.max(0,initial))
    return figure
  }
})()
