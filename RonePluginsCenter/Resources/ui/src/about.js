// ---- The three questions on a plugin's page (pure: node tests them, test/about.test.mjs) ----
// Liran 21.12.2026: "there is a lot of text in one lump ... sections, with questions: what it does, when it is good,
// what is special about it, for every plugin". Every line here is a fact from the product's page or its manual, in the
// house voice (rone-brain/brand/kit/VOICE.md, checked with copycheck.mjs).
// A plugin that comes out after this Center was built brings its own answers in versions.json:
//   "about": { "what": "...", "when": ["...", "..."], "special": ["...", "..."], "pt": { ... }, "es": { ... } }
// They win over the ones here. With neither, the description is split into the same sections (fromDescription).

import { productKey } from './ownership.js'

const ABOUT = {
  RoneStutter: {
    en: { what: 'Turns one sound into a finished stutter fill in the tempo of your song. Drop in a hit, a chord or a word and the fill is rendered at once.',
      when: ['A fill at the end of a phrase, or a roll into the drop', 'A vocal word repeated on the beat', 'Glitch edits you would otherwise cut by hand'],
      special: ['RAMP TO doubles the rate stage by stage, up to 1/64, in one render', 'Every repeat has its own fade, so nothing clicks', 'The result is a clip you drag from the waveform into the arrangement'] },
    pt: { what: 'Transforma um som em um fill de stutter pronto, no tempo da sua música. Solte um hit, um acorde ou uma palavra e o fill é renderizado na hora.',
      when: ['Um fill no fim da frase, ou um roll até o drop', 'Uma palavra do vocal repetida no beat', 'Edições de glitch que você cortaria à mão'],
      special: ['RAMP TO dobra a velocidade em etapas, até 1/64, em um só render', 'Cada repetição tem seu próprio fade, então nada estala', 'O resultado é um clipe que você arrasta da forma de onda para o arranjo'] },
    es: { what: 'Convierte un sonido en un fill de stutter terminado, al tempo de tu tema. Suelta un golpe, un acorde o una palabra y el fill se renderiza al momento.',
      when: ['Un fill al final de la frase, o un redoble hacia el drop', 'Una palabra de la voz repetida en el beat', 'Ediciones de glitch que cortarías a mano'],
      special: ['RAMP TO dobla la velocidad por etapas, hasta 1/64, en un solo render', 'Cada repetición tiene su propio fade, así que nada hace clic', 'El resultado es un clip que arrastras de la forma de onda al arreglo'] },
  },
  ReverseReverb: {
    en: { what: 'Builds a reversed reverb tail from any sample. The swell follows your tempo and lands on the beat.',
      when: ['A swell into a vocal line', 'A riser before a drop or a new section', 'A soft way into a snare or a chord'],
      special: ['Tail lengths from 1/32 to 8 bars, always on the tempo', 'TRANSITION runs the swell straight into the original hit and its decay', 'TREMOLO can speed up towards the end, from 1/4 to 1/32'] },
    pt: { what: 'Cria uma cauda de reverb invertida a partir de qualquer sample. A subida segue o seu tempo e cai no beat.',
      when: ['Uma subida até a entrada do vocal', 'Um riser antes do drop ou de uma nova parte', 'Uma entrada suave para uma caixa ou um acorde'],
      special: ['Caudas de 1/32 a 8 compassos, sempre no tempo', 'TRANSITION leva a subida direto para o som original e sua cauda', 'TREMOLO pode acelerar até o fim, de 1/4 a 1/32'] },
    es: { what: 'Crea una cola de reverb invertida a partir de cualquier sample. La subida sigue tu tempo y cae en el beat.',
      when: ['Una subida hacia una frase de voz', 'Un riser antes del drop o de una nueva sección', 'Una entrada suave para una caja o un acorde'],
      special: ['Colas de 1/32 a 8 compases, siempre al tempo', 'TRANSITION une la subida con el golpe original y su caída', 'TREMOLO puede acelerar hacia el final, de 1/4 a 1/32'] },
  },
  RoneStucker: {
    en: { what: 'One knob grabs the loop and rolls it up tighter and tighter, then lets go right back into the beat.',
      when: ['The last bars before a drop', 'A quick roll in the middle of a groove', 'Live sets, because the whole effect is one knob'],
      special: ['The grab starts on the grid and the release leaves no gap', 'Press GO and the knob climbs by itself and lets go on the downbeat', 'LANDS shows the note the roll ends on, in the key of your song'] },
    pt: { what: 'Um knob captura o loop e o aperta cada vez mais, depois solta direto de volta no beat.',
      when: ['Os últimos compassos antes do drop', 'Um roll rápido no meio do groove', 'Sets ao vivo, porque o efeito inteiro é um knob'],
      special: ['A captura começa no grid e a volta não deixa buraco', 'Aperte GO e o knob sobe sozinho e solta no primeiro tempo', 'LANDS mostra a nota em que o roll termina, no tom da música'] },
    es: { what: 'Una perilla atrapa el loop y lo aprieta cada vez más, y luego lo suelta de vuelta en el beat.',
      when: ['Los últimos compases antes del drop', 'Un redoble rápido en medio del groove', 'Sets en vivo, porque todo el efecto es una perilla'],
      special: ['La captura empieza en la rejilla y al soltar no queda hueco', 'Pulsa GO y la perilla sube sola y suelta en el primer tiempo', 'LANDS muestra la nota en la que termina, en la tonalidad del tema'] },
  },
  RoneThrow: {
    en: { what: 'One knob throws whatever is playing into a delay that opens into a wash. The dry sound is never touched.',
      when: ['The last word of a vocal line', 'A lead or a hook that needs space behind it', 'The end of a phrase, to fill the gap'],
      special: ['The feedback loop cleans itself, so long tails stay behind the mix', 'Turn the knob back and the throw you opened rings on', 'DUAL gives the left and the right side a note value each'] },
    pt: { what: 'Um knob joga o que estiver tocando em um delay que se abre em atmosfera. O som seco nunca é alterado.',
      when: ['A última palavra de uma frase do vocal', 'Um lead ou um hook que precisa de espaço atrás', 'O fim da frase, para preencher o silêncio'],
      special: ['O feedback se limpa sozinho, então caudas longas ficam atrás da mix', 'Volte o knob e o que você jogou continua soando', 'DUAL dá um valor de nota para cada lado'] },
    es: { what: 'Una perilla lanza lo que suena a un delay que se abre en atmósfera. El sonido seco nunca se toca.',
      when: ['La última palabra de una frase de voz', 'Un lead o un hook que necesita espacio detrás', 'El final de una frase, para llenar el hueco'],
      special: ['El feedback se limpia solo, así que las colas largas quedan detrás de la mezcla', 'Baja la perilla y lo que lanzaste sigue sonando', 'DUAL da un valor de nota a cada lado'] },
  },
  RoneClipper: {
    en: { what: 'A hard clipper that cuts the peaks over the line you set, and draws every peak it removed in blue.',
      when: ['Drums and loops that need to be louder', 'Taking short peaks off before a limiter', 'Checking how much the clipping really cuts'],
      special: ['LOW CUT removes the lows that clipping creates, and the ceiling stays', 'DELTA plays only what was cut', 'Oversampling from 1x to 16x, with the same latency at every setting'] },
    pt: { what: 'Um hard clipper que corta os picos acima da linha que você define e desenha em azul cada pico removido.',
      when: ['Baterias e loops que precisam soar mais alto', 'Tirar picos curtos antes de um limiter', 'Conferir quanto o clipping realmente corta'],
      special: ['LOW CUT remove os graves que o clipping cria, e o teto continua no lugar', 'DELTA toca só o que foi cortado', 'Oversampling de 1x a 16x, com a mesma latência em todos'] },
    es: { what: 'Un hard clipper que corta los picos por encima de la línea que marcas y dibuja en azul cada pico que quitó.',
      when: ['Baterías y loops que deben sonar más fuerte', 'Quitar picos cortos antes de un limitador', 'Ver cuánto corta de verdad el clipping'],
      special: ['LOW CUT quita los graves que crea el clipping, y el techo no se mueve', 'DELTA reproduce solo lo que se cortó', 'Oversampling de 1x a 16x, con la misma latencia en todos'] },
  },
  RoneRise: {
    en: { what: 'One knob, INTENSITY, turns your mix into a build-up: the lows leave, the reverb opens, and echoes and noise climb in.',
      when: ['The bars before a drop', 'A breakdown that has to lift', 'A group or the whole mix, without drawing automation'],
      special: ['Back at zero the lows return within milliseconds, so the first kick lands whole', 'TAIL keeps the reverb ringing under the first bar of the drop', 'LAND ON BAR runs the whole rise by itself, over 1 to 32 bars'] },
    pt: { what: 'Um knob, INTENSITY, transforma sua mix em um build-up: os graves saem, o reverb abre, e ecos e ruído sobem.',
      when: ['Os compassos antes do drop', 'Um breakdown que precisa subir', 'Um grupo ou a mix inteira, sem desenhar automação'],
      special: ['De volta ao zero, os graves retornam em milissegundos e o primeiro kick entra inteiro', 'TAIL mantém o reverb soando no primeiro compasso do drop', 'LAND ON BAR faz a subida inteira sozinho, de 1 a 32 compassos'] },
    es: { what: 'Una perilla, INTENSITY, convierte tu mezcla en un build-up: los graves se van, la reverb se abre, y suben ecos y ruido.',
      when: ['Los compases antes del drop', 'Un breakdown que tiene que crecer', 'Un grupo o toda la mezcla, sin dibujar automatización'],
      special: ['De vuelta a cero, los graves regresan en milisegundos y el primer kick entra entero', 'TAIL deja sonar la reverb bajo el primer compás del drop', 'LAND ON BAR hace toda la subida solo, de 1 a 32 compases'] },
  },
  RoneIron: {
    en: { what: 'Turns a vocal into a metallic chop instrument: flattened to the note you pick, sliced onto your MIDI keys and thrown left and right.',
      when: ['Chopped vocal hooks in a drop', 'An acapella that has to sit in the key of your track', 'A rhythm from one short phrase'],
      special: ['The formants stay, so it still sounds like a person', 'GROOVE writes a 16th-note pattern on your tempo', 'ARP turns the chops into a melody over your chord'] },
    pt: { what: 'Transforma um vocal em um instrumento de chops metálicos: afinado na nota que você escolhe, fatiado nas teclas MIDI e jogado de um lado para o outro.',
      when: ['Hooks de vocal picotado no drop', 'Uma acapella que precisa ficar no tom da sua música', 'Um ritmo a partir de uma frase curta'],
      special: ['Os formantes ficam, então ainda soa como uma pessoa', 'GROOVE escreve um padrão de semicolcheias no seu tempo', 'ARP transforma os chops em melodia sobre o seu acorde'] },
    es: { what: 'Convierte una voz en un instrumento de chops metálicos: afinada en la nota que eliges, cortada en tus teclas MIDI y lanzada de lado a lado.',
      when: ['Hooks de voz cortada en un drop', 'Una acapella que debe quedar en la tonalidad de tu tema', 'Un ritmo a partir de una frase corta'],
      special: ['Los formantes se quedan, así que sigue sonando a persona', 'GROOVE escribe un patrón de semicorcheas a tu tempo', 'ARP convierte los chops en una melodía sobre tu acorde'] },
  },
  RoneFlanger: {
    en: { what: 'A flanger for transitions. Sweep it by hand, or press INFINITE and it climbs or falls for as many bars as you need.',
      when: ['The last eight bars before a drop', 'One bar on the drums before a change', 'Slow movement on a lead that stands still'],
      special: ['INFINITE never reaches a top where it has to turn around', 'The sweep is locked to your tempo, from 32 bars to a quarter note', 'GATE switches the effect on a note grid, from 1 bar to 1/32'] },
    pt: { what: 'Um flanger para transições. Varra à mão, ou aperte INFINITE e ele sobe ou desce por quantos compassos você precisar.',
      when: ['Os últimos oito compassos antes do drop', 'Um compasso na bateria antes de uma mudança', 'Movimento lento em um lead parado'],
      special: ['INFINITE nunca chega a um topo onde precise voltar', 'A varredura segue o seu tempo, de 32 compassos a uma semínima', 'GATE liga e desliga o efeito em um grid, de 1 compasso a 1/32'] },
    es: { what: 'Un flanger para transiciones. Bárrelo a mano, o pulsa INFINITE y sube o baja durante los compases que necesites.',
      when: ['Los últimos ocho compases antes del drop', 'Un compás en la batería antes de un cambio', 'Movimiento lento en un lead que está quieto'],
      special: ['INFINITE nunca llega a un tope donde tenga que volver', 'El barrido sigue tu tempo, de 32 compases a una negra', 'GATE enciende y apaga el efecto en una rejilla, de 1 compás a 1/32'] },
  },
  RoneAfterspace: {
    en: { what: 'Reverb, delay and atmosphere in one plugin, for big spaces that stay out of the way of the mix.',
      when: ['Intros and breakdowns', 'A vocal or a lead that needs a large space', 'A bed of sound under the next section, with FREEZE'],
      special: ['The tail steps back while the dry sound plays', 'SILK softens harsh highs in the tail', 'Echoes on your tempo, placed before, inside or after the space'] },
    pt: { what: 'Reverb, delay e atmosfera em um só plugin, para espaços grandes que não atrapalham a mix.',
      when: ['Intros e breakdowns', 'Um vocal ou um lead que precisa de um espaço grande', 'Uma cama de som sob a próxima parte, com FREEZE'],
      special: ['A cauda recua enquanto o som seco toca', 'SILK suaviza os agudos ásperos da cauda', 'Ecos no seu tempo, antes, dentro ou depois do espaço'] },
    es: { what: 'Reverb, delay y atmósfera en un solo plugin, para espacios grandes que no estorban a la mezcla.',
      when: ['Intros y breakdowns', 'Una voz o un lead que necesita un espacio grande', 'Una cama de sonido bajo la siguiente sección, con FREEZE'],
      special: ['La cola se aparta mientras suena el sonido seco', 'SILK suaviza los agudos ásperos de la cola', 'Ecos a tu tempo, antes, dentro o después del espacio'] },
  },
  RONEAnalyzer: {
    en: { what: 'A full set of meters on your computer: spectrum, loudness, stereo picture, the note under your mix and a scope on the bar.',
      when: ['Comparing your mix with a finished record', 'Checking loudness before you send a master', 'Mixing on a laptop, with any sound card or none'],
      special: ['Load a reference and see its curve over yours', 'TO TARGET says how far you are from club, streaming or broadcast loudness', 'It reads your DAW, the sound of the computer or an audio file'] },
    pt: { what: 'Um conjunto completo de medidores no seu computador: espectro, loudness, imagem estéreo, a nota sob a sua mix e um osciloscópio no compasso.',
      when: ['Comparar sua mix com uma música pronta', 'Conferir o loudness antes de enviar a master', 'Mixar no notebook, com qualquer placa de som ou nenhuma'],
      special: ['Carregue uma referência e veja a curva dela sobre a sua', 'TO TARGET diz quanto falta para o loudness de club, streaming ou TV', 'Ele lê a sua DAW, o som do computador ou um arquivo de áudio'] },
    es: { what: 'Un juego completo de medidores en tu ordenador: espectro, loudness, imagen estéreo, la nota bajo tu mezcla y un osciloscopio en el compás.',
      when: ['Comparar tu mezcla con un tema terminado', 'Revisar el loudness antes de enviar un máster', 'Mezclar en un portátil, con cualquier tarjeta de sonido o ninguna'],
      special: ['Carga una referencia y mira su curva sobre la tuya', 'TO TARGET dice cuánto te falta para el loudness de club, streaming o TV', 'Lee tu DAW, el sonido del ordenador o un archivo de audio'] },
  },
  Rone1176: {
    en: { what: 'A fast FET compressor. Turn INPUT up and it compresses harder, then set the level with OUTPUT.',
      when: ['Vocals that have to stay in front', 'Drums and basses that need more bite', 'Room mics and drum buses, with every ratio button pushed in'],
      special: ['Its sound was fitted to measurements of the classic hardware', 'SCOPE draws the output and the gain reduction on the bar of your DAW', 'RATIO has 4, 8, 12, 20 and ALL'] },
    pt: { what: 'Um compressor FET rápido. Suba o INPUT e ele comprime mais, depois acerte o nível no OUTPUT.',
      when: ['Vocais que precisam ficar na frente', 'Baterias e baixos que pedem mais ataque', 'Mics de sala e bus de bateria, com todos os botões de ratio apertados'],
      special: ['O som foi ajustado a medições do hardware clássico', 'SCOPE desenha a saída e a redução de ganho no compasso da sua DAW', 'RATIO tem 4, 8, 12, 20 e ALL'] },
    es: { what: 'Un compresor FET rápido. Sube INPUT y comprime más, luego ajusta el nivel con OUTPUT.',
      when: ['Voces que deben quedar al frente', 'Baterías y bajos que piden más pegada', 'Micros de sala y buses de batería, con todos los botones de ratio pulsados'],
      special: ['Su sonido se ajustó a mediciones del hardware clásico', 'SCOPE dibuja la salida y la reducción de ganancia en el compás de tu DAW', 'RATIO tiene 4, 8, 12, 20 y ALL'] },
  },
  Rone2A: {
    en: { what: 'A slow, smooth compressor with two knobs: PEAK REDUCTION sets how much it levels, GAIN sets the level after it.',
      when: ['A vocal that jumps between loud and quiet', 'A bass that should sit still', 'Pads and other long sounds'],
      special: ['It eases in and lets go gradually, so nothing sounds squeezed', 'Its sound was fitted to measurements of the classic hardware', 'SCOPE shows how it levelled every bar'] },
    pt: { what: 'Um compressor lento e suave com dois knobs: PEAK REDUCTION define quanto ele nivela, GAIN acerta o nível depois.',
      when: ['Um vocal que pula entre alto e baixo', 'Um baixo que precisa ficar firme no lugar', 'Pads e outros sons longos'],
      special: ['Ele entra e solta aos poucos, então nada soa espremido', 'O som foi ajustado a medições do hardware clássico', 'SCOPE mostra como ele nivelou cada compasso'] },
    es: { what: 'Un compresor lento y suave con dos perillas: PEAK REDUCTION marca cuánto nivela, GAIN ajusta el nivel después.',
      when: ['Una voz que salta entre fuerte y suave', 'Un bajo que debe quedarse en su sitio', 'Pads y otros sonidos largos'],
      special: ['Entra y suelta poco a poco, así que nada suena apretado', 'Su sonido se ajustó a mediciones del hardware clásico', 'SCOPE muestra cómo niveló cada compás'] },
  },
  RoneSidechain: {
    en: { what: 'Ducks the bass under the kick with a curve you draw. Every kick starts the curve again.',
      when: ['A kick and a bass that fight for the same place', 'A pad or a synth that should pump with the beat', 'Short and long ducks, from 1/16 to a full bar'],
      special: ['At the first sample of the kick the bass is fully silent, with no click', 'PHASE turns the sub of the bass to meet the kick', 'SPACE cuts the bass only where the kick plays, and only while it plays'] },
    pt: { what: 'Abaixa o baixo sob o kick com uma curva que você desenha. Cada kick recomeça a curva.',
      when: ['Kick e baixo que brigam pelo mesmo lugar', 'Um pad ou synth que deve pulsar com o beat', 'Ducks curtos e longos, de 1/16 a um compasso'],
      special: ['No primeiro sample do kick o baixo está em silêncio total, sem estalo', 'PHASE gira o sub do baixo para encontrar o kick', 'SPACE corta o baixo só onde o kick toca, e só enquanto ele toca'] },
    es: { what: 'Agacha el bajo bajo el kick con una curva que tú dibujas. Cada kick vuelve a empezar la curva.',
      when: ['Un kick y un bajo que pelean por el mismo sitio', 'Un pad o un sinte que debe bombear con el beat', 'Ducks cortos y largos, de 1/16 a un compás'],
      special: ['En la primera muestra del kick el bajo está en silencio total, sin clic', 'PHASE gira el sub del bajo para encontrarse con el kick', 'SPACE corta el bajo solo donde suena el kick, y solo mientras suena'] },
  },
  RoneDelay: {
    en: { what: 'A clear delay. One TIME dial goes through straight, dotted and triplet values, and each one is written out under it.',
      when: ['Echoes on a vocal or a lead, on the tempo', 'Ping-pong between left and right', 'Holding one word and letting it repeat'],
      special: ['The filter sits inside the feedback, so every repeat gets a little darker', 'DUCK lowers the echoes while the sound plays', 'Even at 100% feedback the echoes never climb past 0 dB'] },
    pt: { what: 'Um delay claro. Um dial TIME passa por valores retos, pontuados e em tercina, e cada um aparece escrito embaixo.',
      when: ['Ecos em um vocal ou lead, no tempo', 'Ping-pong entre esquerda e direita', 'Segurar uma palavra e deixá-la repetir'],
      special: ['O filtro fica dentro do feedback, então cada repetição escurece um pouco', 'DUCK abaixa os ecos enquanto o som toca', 'Mesmo com 100% de feedback, os ecos nunca passam de 0 dB'] },
    es: { what: 'Un delay claro. Un dial TIME recorre valores rectos, con puntillo y en tresillo, y cada uno aparece escrito debajo.',
      when: ['Ecos en una voz o un lead, al tempo', 'Ping-pong entre izquierda y derecha', 'Mantener una palabra y dejar que se repita'],
      special: ['El filtro está dentro del feedback, así que cada repetición se oscurece un poco', 'DUCK baja los ecos mientras suena el sonido', 'Incluso con 100% de feedback, los ecos nunca pasan de 0 dB'] },
  },
  RoneReverb: {
    en: { what: 'A light, clean reverb with five knobs and four spaces: Room, Hall, Plate and Cathedral.',
      when: ['A vocal or a lead that must stay clear', 'Drums, pads and sends', 'Very long tails, up to 50 seconds'],
      special: ['DUCK holds the reverb back while you play and opens it in the gaps', 'The picture shows the reverb, and you can drag its start and its end', 'Its EQ works on the reverb only, so the kick and the bass stay dry'] },
    pt: { what: 'Um reverb leve e limpo com cinco knobs e quatro espaços: Room, Hall, Plate e Cathedral.',
      when: ['Um vocal ou um lead que precisa ficar claro', 'Baterias, pads e sends', 'Caudas muito longas, de até 50 segundos'],
      special: ['DUCK segura o reverb enquanto você toca e abre nos espaços', 'A imagem mostra o reverb, e você arrasta o começo e o fim dele', 'O EQ age só no reverb, então kick e baixo ficam secos'] },
    es: { what: 'Una reverb ligera y limpia con cinco perillas y cuatro espacios: Room, Hall, Plate y Cathedral.',
      when: ['Una voz o un lead que debe quedar claro', 'Baterías, pads y envíos', 'Colas muy largas, de hasta 50 segundos'],
      special: ['DUCK frena la reverb mientras tocas y la abre en los huecos', 'La imagen muestra la reverb, y puedes arrastrar su inicio y su final', 'Su EQ actúa solo en la reverb, así que kick y bajo quedan secos'] },
  },
  RoneFilter: {
    en: { what: 'A high pass and a low pass on two big knobs, with a graph you can grab with the mouse.',
      when: ['A build-up or a fake drop over 1 to 16 bars', 'Cleaning lows and highs while you mix', 'Moving both filters with one hand, on the DJ knob'],
      special: ['DROP closes the filters and opens them fully on the exact bar line', 'PITCH climbs into the note of your bass and is gone on the drop', 'Slopes from 6 to 48 dB/oct'] },
    pt: { what: 'Um passa-altas e um passa-baixas em dois knobs grandes, com um gráfico que você pega com o mouse.',
      when: ['Um build-up ou fake drop de 1 a 16 compassos', 'Limpar graves e agudos durante a mix', 'Mover os dois filtros com uma mão, no knob DJ'],
      special: ['DROP fecha os filtros e os abre por completo na linha exata do compasso', 'PITCH sobe até a nota do seu baixo e some no drop', 'Inclinações de 6 a 48 dB/oct'] },
    es: { what: 'Un pasa altos y un pasa bajos en dos perillas grandes, con una gráfica que agarras con el ratón.',
      when: ['Un build-up o un fake drop de 1 a 16 compases', 'Limpiar graves y agudos mientras mezclas', 'Mover los dos filtros con una mano, en la perilla DJ'],
      special: ['DROP cierra los filtros y los abre del todo en la línea exacta del compás', 'PITCH sube hasta la nota de tu bajo y desaparece en el drop', 'Pendientes de 6 a 48 dB/oct'] },
  },
  RoneGrain: {
    en: { what: 'A granular instrument. Drop a sample, play a note, and it plays the sound back in small overlapping grains.',
      when: ['Slowing a vocal without changing its pitch', 'Holding one syllable until it becomes a pad', 'Playing a phrase backwards, word by word'],
      special: ['Every grain is drawn on the sample while it plays', 'ONE KNOB moves all five controls together, in six directions', 'Everything you hear is recorded, ready to drag onto a track'] },
    pt: { what: 'Um instrumento granular. Solte um sample, toque uma nota, e ele toca o som em pequenos grãos sobrepostos.',
      when: ['Desacelerar um vocal sem mudar a afinação', 'Segurar uma sílaba até virar um pad', 'Tocar uma frase de trás para frente, palavra por palavra'],
      special: ['Cada grão é desenhado no sample enquanto toca', 'ONE KNOB move os cinco controles juntos, em seis direções', 'Tudo que você ouve é gravado, pronto para arrastar para uma pista'] },
    es: { what: 'Un instrumento granular. Suelta un sample, toca una nota, y reproduce el sonido en pequeños granos superpuestos.',
      when: ['Ralentizar una voz sin cambiar su tono', 'Mantener una sílaba hasta que sea un pad', 'Tocar una frase al revés, palabra por palabra'],
      special: ['Cada grano se dibuja sobre el sample mientras suena', 'ONE KNOB mueve los cinco controles juntos, en seis direcciones', 'Todo lo que oyes queda grabado, listo para arrastrar a una pista'] },
  },
  RoneHook: {
    en: { what: 'Finds spoken lines and sung phrases. Type a word and it lists every moment the word is said in videos, ready to play.',
      when: ['One spoken line for a drop or an intro', 'You remember the idea and forgot the exact words', 'The voice you found has music behind it'],
      special: ['It separates the voice from the music on your own computer', 'MEANING finds moments that say the same thing in other words', 'FIT TO TRACK puts the line in your key and tempo'] },
    pt: { what: 'Encontra falas e frases cantadas. Digite uma palavra e ele lista cada momento em que ela é dita em vídeos, pronto para ouvir.',
      when: ['Uma fala para um drop ou uma intro', 'Você lembra da ideia e esqueceu as palavras exatas', 'A voz que você achou tem música atrás'],
      special: ['Ele separa a voz da música no seu próprio computador', 'MEANING acha momentos que dizem o mesmo com outras palavras', 'FIT TO TRACK coloca a frase no seu tom e tempo'] },
    es: { what: 'Encuentra frases habladas y cantadas. Escribe una palabra y lista cada momento en que se dice en videos, listo para oír.',
      when: ['Una frase hablada para un drop o una intro', 'Recuerdas la idea y olvidaste las palabras exactas', 'La voz que encontraste tiene música detrás'],
      special: ['Separa la voz de la música en tu propio ordenador', 'MEANING encuentra momentos que dicen lo mismo con otras palabras', 'FIT TO TRACK pone la frase en tu tonalidad y tempo'] },
  },
  RoneListen: {
    en: { what: 'Plays your mix live on a phone while you work. Put it last on the master and send the link.',
      when: ['Hearing the mix on a phone or in the car', 'A client or a partner who is not in the studio', 'Collecting notes on a mix'],
      special: ['The listener opens a link and installs nothing', 'Notes from the phone land on the exact bar they heard', 'Up to 25 listeners on one link, in OPUS or uncompressed WAV'] },
    pt: { what: 'Toca a sua mix ao vivo no celular enquanto você trabalha. Coloque por último na master e envie o link.',
      when: ['Ouvir a mix no celular ou no carro', 'Um cliente ou parceiro que não está no estúdio', 'Reunir comentários sobre a mix'],
      special: ['Quem ouve abre um link e não instala nada', 'As notas do celular caem no compasso exato que a pessoa ouviu', 'Até 25 ouvintes em um link, em OPUS ou WAV sem compressão'] },
    es: { what: 'Reproduce tu mezcla en vivo en un teléfono mientras trabajas. Ponlo al final del máster y envía el enlace.',
      when: ['Oír la mezcla en el teléfono o en el coche', 'Un cliente o socio que no está en el estudio', 'Reunir notas sobre una mezcla'],
      special: ['Quien escucha abre un enlace y no instala nada', 'Las notas del teléfono caen en el compás exacto que oyó', 'Hasta 25 oyentes en un enlace, en OPUS o WAV sin comprimir'] },
  },
  RoneFuzz: {
    en: { what: 'A fuzz in four bands for the rolling bass. Each band has its own drive and level.',
      when: ['A bass that needs grit in one place only', 'A bass line whose key changes from track to track', 'Colour on a sound that should not turn into distortion'],
      special: ['Where two bands meet the phase turns, and that is the colour you hear', 'KEY fits the bands to the note of your bass', 'MATCH takes the extra level away, so you compare at the same loudness'] },
    pt: { what: 'Um fuzz em quatro bandas para o rolling bass. Cada banda tem seu próprio drive e nível.',
      when: ['Um baixo que pede sujeira em um só lugar', 'Uma linha de baixo que muda de tom de uma faixa para outra', 'Cor em um som que não pode virar distorção'],
      special: ['Onde duas bandas se encontram a fase gira, e essa é a cor que você ouve', 'KEY ajusta as bandas à nota do seu baixo', 'MATCH tira o volume extra, para você comparar no mesmo loudness'] },
    es: { what: 'Un fuzz en cuatro bandas para el rolling bass. Cada banda tiene su propio drive y nivel.',
      when: ['Un bajo que pide suciedad en un solo sitio', 'Una línea de bajo que cambia de tono de un tema a otro', 'Color en un sonido que no debe volverse distorsión'],
      special: ['Donde se encuentran dos bandas la fase gira, y ese es el color que oyes', 'KEY ajusta las bandas a la nota de tu bajo', 'MATCH quita el nivel extra, para comparar al mismo volumen'] },
  },
  RoneWide: {
    en: { what: 'Opens a sound out to the sides or closes it toward mono, band by band.',
      when: ['A pad, a lead or an effect that sounds narrow', 'A mono sound that has no sides to open', 'Keeping the bass in the middle'],
      special: ['PHASE SAFE keeps the sound in phase however far you open it', 'SPREAD and DOUBLE leave the mono sum exactly as it was', 'MOTION draws the width over time, on your tempo'] },
    pt: { what: 'Abre um som para os lados ou o fecha em direção ao mono, banda por banda.',
      when: ['Um pad, um lead ou um efeito que soa estreito', 'Um som mono que não tem lados para abrir', 'Manter o grave no centro'],
      special: ['PHASE SAFE mantém o som em fase por mais que você abra', 'SPREAD e DOUBLE deixam a soma mono exatamente como era', 'MOTION desenha a largura ao longo do tempo, no seu andamento'] },
    es: { what: 'Abre un sonido hacia los lados o lo cierra hacia mono, banda por banda.',
      when: ['Un pad, un lead o un efecto que suena estrecho', 'Un sonido mono que no tiene lados para abrir', 'Mantener el bajo en el centro'],
      special: ['PHASE SAFE mantiene el sonido en fase por mucho que lo abras', 'SPREAD y DOUBLE dejan la suma mono exactamente como estaba', 'MOTION dibuja la anchura en el tiempo, a tu tempo'] },
  },
  RonePanorama: {
    en: { what: 'Puts a sound anywhere between the left and the right speaker, and moves it there in time with the song.',
      when: ['Hats and percussion that move from side to side', 'A place of its own for every sound in the mix', 'Movement on a wide pad that keeps both its sides'],
      special: ['You draw the movement on a lane that edits like an FL Studio automation clip', 'HIT takes one step on every hit', 'BASS CENTER keeps the low end in the middle'] },
    pt: { what: 'Coloca um som em qualquer ponto entre a caixa esquerda e a direita, e o move ali no tempo da música.',
      when: ['Hats e percussão que vão de um lado ao outro', 'Um lugar próprio para cada som da mix', 'Movimento em um pad largo que mantém os dois lados'],
      special: ['Você desenha o movimento em uma pista que se edita como um automation clip do FL Studio', 'HIT dá um passo a cada batida', 'BASS CENTER mantém o grave no centro'] },
    es: { what: 'Coloca un sonido en cualquier punto entre el altavoz izquierdo y el derecho, y lo mueve ahí al tiempo del tema.',
      when: ['Hats y percusión que van de lado a lado', 'Un lugar propio para cada sonido de la mezcla', 'Movimiento en un pad ancho que conserva sus dos lados'],
      special: ['Dibujas el movimiento en una pista que se edita como un automation clip de FL Studio', 'HIT da un paso en cada golpe', 'BASS CENTER mantiene los graves en el centro'] },
  },
  RoneTimer: {
    en: { what: 'Counts the hours you really work on a track: only while your hands are in the DAW.',
      when: ['Knowing how long a track really took', 'Seeing where the time went: editing, listening or away', 'Comparing all your projects by hours'],
      special: ['It stops when nothing happens and starts again with your next move', 'INSIDE THE PROJECT counts the audio, synths and plugins in the saved project', 'The sound passes through untouched, with zero latency'] },
    pt: { what: 'Conta as horas em que você realmente trabalha em uma faixa: só enquanto suas mãos estão na DAW.',
      when: ['Saber quanto tempo uma faixa realmente levou', 'Ver para onde foi o tempo: editando, ouvindo ou fora', 'Comparar todos os seus projetos por horas'],
      special: ['Ele para quando nada acontece e volta no seu próximo movimento', 'INSIDE THE PROJECT conta o áudio, os synths e os plugins do projeto salvo', 'O som passa intacto, com latência zero'] },
    es: { what: 'Cuenta las horas que de verdad trabajas en un tema: solo mientras tus manos están en el DAW.',
      when: ['Saber cuánto tiempo llevó de verdad un tema', 'Ver en qué se fue el tiempo: editando, escuchando o fuera', 'Comparar todos tus proyectos por horas'],
      special: ['Se detiene cuando no pasa nada y sigue con tu próximo movimiento', 'INSIDE THE PROJECT cuenta el audio, los sintes y los plugins del proyecto guardado', 'El sonido pasa intacto, con latencia cero'] },
  },
  RoneTonic: {
    en: { what: 'Puts hats, percussion and loops in the note of your track, without changing their pitch.',
      when: ['A hat loop that rings at a note the track is not in', 'A percussion loop that fights with the bass or the lead', 'Tops from a sample pack, made for another key'],
      special: ['The pitch never moves, so every hit keeps its attack and its groove', 'The loop\'s own rings that clash go down, only while they ring', 'BEFORE shows about which note stands out in the loop as it came in'] },
    pt: { what: 'Coloca hats, percussão e loops na nota da sua faixa, sem mudar o pitch deles.',
      when: ['Um loop de hats que ressoa em uma nota fora da faixa', 'Um loop de percussão que briga com o baixo ou o lead', 'Tops de um sample pack feitos para outro tom'],
      special: ['O pitch nunca se move, então cada batida mantém seu ataque e seu groove', 'As ressonâncias do loop que brigam com a nota descem, só enquanto soam', 'BEFORE mostra mais ou menos qual nota se destaca no loop como ele chegou'] },
    es: { what: 'Pone los hats, la percusión y los loops en la nota de tu tema, sin cambiar su pitch.',
      when: ['Un loop de hats que resuena en una nota ajena al tema', 'Un loop de percusión que choca con el bajo o el lead', 'Tops de un sample pack hechos para otra tonalidad'],
      special: ['El pitch nunca se mueve, así que cada golpe conserva su ataque y su groove', 'Las resonancias del loop que chocan bajan, solo mientras suenan', 'BEFORE muestra más o menos qué nota destaca en el loop tal como llegó'] },
  },
  RoneMax: {
    en: { what: 'One big knob that opens a sound up: the quiet details come forward and the loud peaks are held back.',
      when: ['Drums, basses and leads that should feel closer', 'Vocals whose quiet parts get lost', 'The mix bus, a small turn at a time'],
      special: ['AUTO takes back part of the extra level, so you hear the change itself', 'LOW, MID and HIGH lean on one zone by up to 6 dB', 'PEAK SAFE keeps everything under -0.5 dBFS'] },
    pt: { what: 'Um knob grande que abre o som: os detalhes baixos vêm para a frente e os picos altos ficam contidos.',
      when: ['Baterias, baixos e leads que devem soar mais perto', 'Vocais em que as partes baixas se perdem', 'O bus da mix, girando pouco'],
      special: ['AUTO tira parte do volume extra, para você ouvir a mudança em si', 'LOW, MID e HIGH pesam em uma zona, em até 6 dB', 'PEAK SAFE mantém tudo abaixo de -0.5 dBFS'] },
    es: { what: 'Una perilla grande que abre el sonido: los detalles suaves salen al frente y los picos fuertes quedan contenidos.',
      when: ['Baterías, bajos y leads que deben sentirse más cerca', 'Voces cuyas partes suaves se pierden', 'El bus de mezcla, girando poco'],
      special: ['AUTO quita parte del nivel extra, para que oigas el cambio en sí', 'LOW, MID y HIGH cargan sobre una zona, hasta 6 dB', 'PEAK SAFE mantiene todo por debajo de -0.5 dBFS'] },
  },
}
const BY_KEY = new Map(Object.entries(ABOUT).map(([id, v]) => [productKey(id), v]))

const text = (v) => (typeof v === 'string' ? v.trim() : '')
const lines = (v) => (Array.isArray(v) ? v : [v]).map(text).filter(Boolean).slice(0, 4)
const clean = (a) => {
  const o = a && typeof a === 'object' ? { what: text(a.what), when: lines(a.when), special: lines(a.special) } : null
  return o && o.what ? o : null
}

/** No answers anywhere (a plugin in development): the first sentence says what it does, the rest go under "special". */
export function fromDescription (description) {
  const parts = []
  let rest = String(description || '').trim()
  while (rest) {                                   // no lookbehind: old Macs
    const m = /[.!?](?=\s+[A-Z0-9])/.exec(rest)
    const end = m ? m.index + 1 : rest.length
    parts.push(rest.slice(0, end).trim())
    rest = rest.slice(end).trim()
  }
  return { what: parts[0] || '', when: [], special: parts.slice(1, 5).map(s => s.replace(/\.$/, '')) }
}

/** { what, when: [], special: [] } of a plugin in `lang`: the manifest's own answers, then the ones here, then its description. */
export function aboutOf (plugin, lang = 'en', description = plugin?.description) {
  const own = plugin?.about && typeof plugin.about === 'object' ? plugin.about : null
  const ours = BY_KEY.get(productKey(plugin?.id)) || null
  return clean(own?.[lang]) || clean(own) || clean(ours?.[lang]) || clean(ours?.en) || fromDescription(description)
}

export const _about = ABOUT
