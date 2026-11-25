import re,sys
SRC='/home/claude/gish-android/native/freegish/game/english.h'
OUT='/home/claude/gish-android/native/android_lang_game.h'
def L(s): return s.split('\n')

# ---------- BLOCKS: prefix -> (es, pt, it) lists of lines ----------
B={}
B['TXT_DIALOG2_LINE']=(L("""Mira lo que ha traído
el gato, si es nuestro
viejo colega Gish...
¿qué decís, chicos?
Vamos a darle al
viejo Gishy un buen
rato... ¡A LO
CUBO DE MIEL!
 
"""),L("""Olha só o que o gato
arrastou pra cá, é o
nosso velho amigo
Gish... o que acham,
rapazes? Vamos dar ao
velho Gishy uma boa
diversão... ESTILO
BALDE DE LATRINA!
 
"""),L("""Guarda un po' chi ha
portato il gatto, è
il nostro vecchio
amico Gish... che ne
dite, ragazzi? Diamo
al vecchio Gishy
un bel divertimento...
STILE SECCHIO
DEL MIELE!
"""))
B['TXT_DIALOG3_LINE']=(L("""Vaya, vaya, vaya,
si es una de esas
cosas gelatinosas...
JAR JAR JAR, esta
no se me escapa tan
fácil, no señó. ¿Pa
qué pones esa cara
de susto, eh?
 """),L("""Ora, ora, ora, é
uma daquelas coisas
melecas... HAR HAR
HAR, essa aí num
vai fugir assim tão
fácil não. Por que
tá com essa cara de
preocupado, hein?
 """),L("""Ma guarda un po', è
una di quelle cose
mollicce... HAR HAR
HAR, questa qui mica
scappa così facile.
Perché hai quella
faccia preoccupata,
eh?
 """))
B['TXT_DIALOG4_LINE']=(L("""Yo só vengo a charlar
na más... JAR JAR JAR,
el güen Paunchy va a
cocinar un gumbo
alquitranástico esta
noche, te lo garantizo
 
 
 """),L("""Eu só quero conversar,
só isso.. HAR HAR HAR,
o bom e velho Paunchy
vai preparar um gumbo
alcatranástico essa
noite, eu garanto
 
 
 """),L("""Voglio solo parlare,
tutto qua... HAR HAR
HAR, il buon vecchio
Paunchy stasera
cucinerà un gumbo
catramoso, garantito
 
 
 """))
B['TXT_DIALOG5_LINE']=(L("""Oh, mira quién es,
hermana, es el Gish...
Sii, Gish... Te hemos
estado esperando,
pequeño, tienes muchos
admiradores
'decididos'...Sii,
decididos..
 
 """),L("""Ah, olha quem é,
irmã, é o Gish...Siim,
o Gish... Estávamos
te esperando, pequeno,
você tem muitos
admiradores
'determinados'...Siim,
determinados..
 
 """),L("""Oh, guarda chi c'è,
sorella, il Gish...
Sìì, Gish... Ti
aspettavamo, piccolo,
hai molti ammiratori
'determinati'...Sìì,
determinati..
 
 
 """))
B['TXT_DIALOG6_LINE']=(L("""Tu pequeña aventura
acaba aquí, ya no
hay final feliz
para ti...
Sii, nada de final
feliz
¡para ti!"""),L("""Sua pequena aventura
termina aqui, agora
não há final feliz
para você...
Siim, nada de final
feliz
pra você!"""),L("""La tua piccola
avventura finisce qui,
non c'è lieto fine
per te ora...
Sìì, nessun lieto
fine
per te!"""))
B['TXT_DIALOG7_LINE']=(L("""RRRAAAWLL, ¡TÚ OTRA
VEZ! ¡TE ARRANCARÉ
LA CARNE DE LOS
HUESOS!!!
RRRAAAWLL!..
Espera... No eres
ella...
¿otra mancha de
alquitrán? rrrrrr.."""),L("""RRRAAAWLL, VOCÊ DE
NOVO! VOU ARRANCAR A
CARNE DOS SEUS
OSSOS!!!
RRRAAAWLL!..
Espera.. Você não é
ela...
outra bolha de
alcatrão? rrrrrr.."""),L("""RRRAAAWLL, ANCORA TU!
TI STRAPPERÒ LA
CARNE DALLE
OSSA!!!
RRRAAAWLL!..
Aspetta.. Non sei
lei...
un'altra macchia di
catrame? rrrrrr.."""))
B['TXT_DIALOG8_LINE']=(L("""De todos modos, ¡te
voy a enseñar a no
molestar mi
sueño!
¡Prepárate para
ser triturado!"""),L("""Seja como for, vou
te ensinar a não
perturbar meu
sono!
Prepare-se para
ser triturado!"""),L("""Comunque ti insegno
a non disturbare
il mio
sonno!
Preparati a
essere triturato!"""))
B['TXT_DIALOG9_LINE']=(L("""Ah, nos vemos otra
vez, pequeño....
Sii, otra vez....
¿Te gustan nuestros
ingeniosos disfraces,
pequeño Gish? Creo
que pasamos muy
desapercibidos..Sii,
muy bien..."""),L("""Ah, nos encontramos
de novo, pequeno....
Siim, de novo....
Gosta dos nossos
disfarces espertos,
pequeno Gish? Acho
que nos camuflamos
muito bem..Siim,
muito bem..."""),L("""Ah, ci rivediamo,
piccolo....
Sìì, ancora....
Ti piacciono i nostri
astuti travestimenti,
piccolo Gish? Credo
che ci mimetizziamo
benone..Sìì,
benone..."""))
B['TXT_DIALOG10_LINE']=(L("""¡BAH! ¡Basta de
charla, renacuajo,
esta vez no será
tan fácil..Sii, nada
de feliz para ti!!"""),L("""BAH! Chega de papo,
pirralho, dessa vez
não vai ser tão
fácil..Siim, nada
de feliz pra você!!"""),L("""BAH! Basta ciance,
pesciolino, stavolta
non sarà così
facile..Sìì, niente
lieto fine per te!!"""))
B['TXT_DIALOG11_LINE']=(L("""Hola, Gish
¿Qué, no te acuerdas
de mí? Fuimos al
mismo instituto, me
sentaba detrás de ti
en mates, ¡viví al
lado de tu casa
durante 6 años!
¿CÓMO PUEDES NO
SABER
QUIÉN SOY?
¡Cada día te veo
con ELLA!
No es justo...no
está bien...tú
deberías ser MÍO,
ella jamás podría
quererte como yo
¡GISH! ¡NOSOTROS
debemos estar juntos!
¡HERA+GISH=AMOR REAL!
¡CÁSATE CONMIGO,
GISH, CÁSATE YA EN
ESTA IGLESIA O TU
ZORRITA DE NOVIA
NO VIVIRÁ PARA VER
LA LUZ DEL
DÍA!
@@
¿QUÉ ES ESO DE NO?
¡PERDEDOR, CÓMO TE
ATREVES A RECHAZARME!
¡SI YO NO TE TENGO...
¡NADIE PUEDE!"""),L("""Olá, Gish
O quê, não lembra
de mim? Estudamos no
mesmo colégio, eu
sentava atrás de você
na aula de mate, eu
morava do lado da
sua casa por 6 anos!
COMO PODE NÃO
SABER
QUEM EU SOU?
Todo dia eu vejo
você com ELA!
Não é... simplesmente
não é certo... você
devia ser MEU,
ela nunca poderia
te amar como eu
GISH! NÓS fomos feitos
pra ficar juntos!
HERA+GISH=AMOR REAL!
CASE COMIGO, GISH,
CASE COMIGO AGORA
NESTA IGREJA OU SUA
NAMORADA VAGABUNDA
NUNCA VAI VIVER
PRA VER A LUZ
DO DIA!
@@
COMO ASSIM NÃO!
SEU FRACASSADO, COMO
OUSA ME REJEITAR!
SE NÃO TE TENHO...
NINGUÉM TERÁ!"""),L("""Ciao Gish
Come, non ti ricordi
di me? Siamo andati
nello stesso liceo,
ti stavo dietro a
matematica, abitavo
accanto a te da 6
anni! COME PUOI
NON SAPERE
CHI SONO
IO?
Ogni giorno ti vedo
con LEI!
Non è... non è giusto
...tu dovresti essere
MIO,
lei non potrebbe mai
amarti come ti amo io
GISH! NOI siamo fatti
per stare insieme!
HERA+GISH=AMORE VERO!
SPOSAMI GISH,
SPOSAMI ORA IN
QUESTA CHIESA O LA TUA
FIDANZATA SGUALDRINA
NON VIVRÀ PER VEDERE
LA LUCE
DEL GIORNO!
@@
CHE VUOL DIRE NO!
PERDENTE, COME OSI
RIFIUTARMI! SE NON
POSSO AVERTI...
NESSUNO PUÒ!"""))
B['TXT_DIALOG12_LINE']=(L("""¡SOY SATAN!!!
Has demostrado tu
valía, únete a mí
en mi misión de
dominar el mundo y
te daré vida eterna.
¿Unirte a Satan?
*OK
 Nunca
¿Unirte a Satan?
 OK
*Nunca
Vale, mola, ahora no
tengo ningún plan de
dominación mundial,
¿tienes alguna idea?
¿No? Bueno, dame un
tiempo para pensar
algo...
Maldita sea, no soy
muy de ideas...
Me tengo que ir
¿Seguro que no quieres
quedarte? Tengo un
montón de DVDs, tele de
plasma, Triptych...
Vale, bien, lo que
quieras, tío, solo te di
la vida eterna.
Muy bien entonces,
¡PREPÁRATE A MORIR!!!"""),L("""EU SOU SATAN!!!
Você provou seu valor
pra mim, junte-se a
mim na minha busca de
dominar o mundo e eu
lhe darei vida eterna.
Juntar-se a Satan?
*OK
 Nunca
Juntar-se a Satan?
 OK
*Nunca
Beleza, é que eu não
tenho um plano de
dominação mundial
agora, tem ideias?
Não? Tá bom, me dê
um tempo pra bolar
alguma coisa...
Droga, eu não sou
bom de ideias...
Preciso ir
Tem certeza que não
quer ficar? Tenho um
monte de DVDs, uma TV
de plasma, Triptych...
Tá, beleza, que seja,
cara, só te dei a vida
eterna.
Pois bem,
PREPARE-SE PRA MORRER!"""),L("""IO SONO SATAN!!!
Hai dimostrato il tuo
valore, unisciti a me
nel mio piano per
dominare il mondo e
ti darò vita eterna.
Unirti a Satan?
*OK
 Mai
Unirti a Satan?
 OK
*Mai
OK bene, non ho un
piano di dominio del
mondo al momento, hai
idee?
No? Va bene, dammi
un po' di tempo per
inventare qualcosa...
Accidenti, non sono
uno da idee...
Devo andare
Sicuro di non voler
restare? Ho un sacco
di DVD, una TV al
plasma, Triptych...
OK, va bene, come
vuoi amico, ti ho dato
solo la vita eterna.
Molto bene,
PREPARATI A MORIRE!!!"""))
B['TXT_TUTORIAL_LINE']=(L("""Pulsa '/s' para deslizarte por
el agujero.
A veces los interruptores y
botones abren puertas.
Pulsa '/s' para pegarte a
la pared. Pulsa '/s' para
empezar a trepar
Algunos bloques no son pegajosos.
Tienes que saltar. Pulsa '/s' para saltar.
Gish salta mejor cuando está más comprimido.
Mantener arriba, abajo y saltar te
ayudará a llegar más y más alto.
Pulsa '/s' para ser súper PESADO y romper
estos bloques. Es más difícil matarte si pesas.
Pulsa '/s' para pegarte a
la pared. Pulsa arriba y hacia
ella para trepar. Si estás
pegado al suelo, suéltate
rápido y luego pulsa pegarse"""),L("""Aperte '/s' para deslizar pelo
buraco.
Interruptores e botões às vezes
abrem portas.
Aperte '/s' para grudar na
parede. Aperte '/s' para
começar a escalar
Alguns blocos não grudam.
Você precisa pular. Aperte '/s' para pular.
Gish pula melhor quando está mais comprimido.
Segurar cima, baixo e pular vai
ajudar a ir cada vez mais alto.
Aperte '/s' para ficar SUPER PESADO e quebrar
esses blocos. É mais difícil te matar se está pesado.
Aperte '/s' para grudar na
parede. Aperte cima e na direção
dela para escalar. Se estiver
grudado no chão, solte rápido
e então aperte a tecla grudar"""),L("""Premi '/s' per scivolare giù
nel buco.
Interruttori e pulsanti a volte
aprono le porte.
Premi '/s' per attaccarti alla
parete. Premi '/s' per
iniziare a scalare
Alcuni blocchi non si attaccano.
Devi saltare. Premi '/s' per saltare.
Gish salta meglio quando è più compresso.
Tenendo premuti su, giù e salto
salirai sempre più in alto.
Premi '/s' per diventare SUPER PESANTE e rompere
questi blocchi. Sei più duro da uccidere da pesante.
Premi '/s' per attaccarti alla
parete. Premi su e verso la
parete per scalare. Se sei
attaccato al pavimento, lascia
subito e premi attaccarsi"""))
TAIL=(L("""Nunca más se supo de Hera,
aunque algunos dicen oírla
llamar a Gish desde las
profundidades de Gehenna. Por
desgracia, hoy nadie parece
recordar quién era..."""),L("""Nunca mais se ouviu falar de Hera,
mas alguns dizem ouvi-la chamar
o nome de Gish das profundezas
de Gehenna. Tristemente, até
hoje ninguém parece lembrar
quem ela era..."""),L("""Di Hera non si seppe più nulla,
anche se alcuni dicono di sentirla
chiamare il nome di Gish dalle
profondità di Gehenna. Purtroppo,
ancora oggi nessuno sembra
ricordare chi fosse..."""))
HEAD=(L("""Tras rescatar a Brea de las garras
de la psicópata obsesa de Hera,
Gish y Brea se hicieron famosos
entomólogos en todo el mundo y
celebraron el primer matrimonio
legal entre especies del mundo"""),L("""Após resgatar Brea das garras da
psicopata obcecada Hera, Gish e
Brea se tornaram entomologistas
famosos no mundo todo e tiveram
o primeiro casamento legal entre
espécies diferentes do mundo"""),L("""Dopo aver salvato Brea dalle
grinfie di quella psicopatica
ossessionata di Hera, Gish e
Brea divennero entomologi di
fama mondiale e celebrarono il
primo matrimonio legale tra specie"""))
BHEAD=(L("""Tras dejar caer a Brea al foso
de lava, Gish llevó una vida
de celibato, dedicando casi
todo su tiempo a organizaciones
benéficas especializadas en dar
a conocer la lava al gran
público."""),L("""Depois de deixar Brea cair no
poço de lava, Gish levou uma vida
de celibato, dedicando a maior
parte do tempo a organizações
de caridade especializadas em
levar a consciência sobre a lava
ao grande público."""),L("""Dopo aver lasciato cadere Brea
nella fossa di lava, Gish visse
una vita di celibato, dedicando
gran parte del tempo a enti di
beneficenza specializzati nel
far conoscere la lava al
grande pubblico."""))
B['TXT_ENDING_LINE']=tuple(h+t for h,t in zip(HEAD,TAIL))
B['TXT_ENDING_BAD_LINE']=tuple(h+t for h,t in zip(BHEAD,TAIL))

# ---------- single strings: name -> (es, pt, it) ----------
S={}
def a(name,es,pt,it): S[name]=(es,pt,it)
a('TXT_TOUCHDOWN_GRAY',"¡Touchdown Gray!","Touchdown Gray!","Touchdown Gray!")
a('TXT_FIELDGOAL_GRAY',"¡Gol de campo Gray!","Field goal do Gray!","Field Goal Gray!")
a('TXT_TOUCHDOWN_GISH',"¡Touchdown Gish!","Touchdown Gish!","Touchdown Gish!")
a('TXT_FIELDGOAL_GISH',"¡Gol de campo Gish!","Field goal do Gish!","Field Goal Gish!")
a('TXT_GRAYWINS_ROUND',"¡Gray gana la ronda!","Gray vence a rodada!","Gray vince il round!")
a('TXT_GISHWINS_ROUND',"¡Gish gana la ronda!","Gish vence a rodada!","Gish vince il round!")
a('TXT_COMBO',"Combo","Combo","Combo")
a('TXT_GETREADY',"Prepárate","Preparar","Preparati")
a('TXT_TIE',"¡Empate!","Empate!","Pareggio!")
a('TXT_TUTORIAL_MOVEMENT',"Movimiento","Movimento","Movimento")
a('TXT_TUTORIAL_STICK',"Pegarse","Grudar","Attaccarsi")
a('TXT_TUTORIAL_JUMP',"Saltar","Pular","Saltare")
a('TXT_TUTORIAL_SLIDE',"Deslizarse","Deslizar","Scivolare")
a('TXT_TUTORIAL_HEAVY',"Pesado","Pesado","Pesante")
a('TXT_LOADING',"Cargando...","Carregando...","Caricamento...")
a('TXT_TURBO_EDITION',"Edición Turbo","Edição Turbo","Edizione Turbo")
a('TXT_NUMOFPLAYERS',"Jugadores de campaña:","Jogadores da campanha:","Giocatori campagna:")
a('TXT_EXIT',"Salir","Sair","Esci")
a('TXT_START',"Empezar","Iniciar","Inizia")
a('TXT_VERSUS',"Versus","Versus","Versus")
a('TXT_OPTIONS',"Opciones","Opções","Opzioni")
a('TXT_CREDITS',"Créditos","Créditos","Crediti")
a('TXT_BUYNOW',"¡Compra ya!","Compre agora!","Acquista ora!")
a('TXT_BACK',"Atrás","Voltar","Indietro")
a('TXT_PRESS_JUMP_BUTTON',"Pulsa saltar para unirte","Aperte pular para entrar","Premi salto per unirti")
a('TXT_PRESS_HEAVY_BUTTON',"Pulsa pesado para salir","Aperte pesado para sair","Premi pesante per uscire")
a('TXT_PRESS_RIGHT_CLICK_TO_LEAVE',"Clic derecho en un preset para salir","Clique direito num preset para sair","Clic destro su un preset per uscire")
a('TXT_PRESS_DELETE_TO_LEAVE',"Pulsa suprimir para quitar el último preset","Aperte delete para remover o último preset","Premi canc per rimuovere l'ultimo preset")
a('TXT_TOO_FEW_PlAYERS',"¡Faltan jugadores! Mínimo /i","Poucos jogadores! Mínimo: /i","Troppo pochi giocatori! Min. /i")
a('TXT_SUMO',"Sumo","Sumo","Sumo")
a('TXT_FOOTBALL',"Fútbol","Futebol","Calcio")
a('TXT_GREED',"Codicia","Ganância","Avidità")
a('TXT_DUEL',"Duelo","Duelo","Duello")
a('TXT_DRAGSTER',"Dragster","Dragster","Dragster")
a('TXT_COLLECTION',"Colección","Coleção","Collezione")
a('TXT_RACING',"Carreras","Corrida","Corsa")
a('TXT_NEXT',"Siguiente","Próximo","Avanti")
a('TXT_DESIGN',"Diseño","Design","Design")
a('TXT_PROGRAMMING',"Programación","Programação","Programmazione")
a('TXT_ART',"Arte","Arte","Arte")
a('TXT_SOUND_MUSIC',"Sonido//Música","Som//Música","Suoni//Musica")
a('TXT_ADDITIONAL_DIALOG',"Diálogos y sonidos extra","Diálogos e sons adicionais","Dialoghi e suoni aggiuntivi")
a('TXT_ADDITIONAL_CONTENT',"Diseño de niveles y arte extra","Design de níveis e arte extra","Level design e arte aggiuntivi")
a('TXT_THANKS',"Gracias","Obrigado","Grazie")
a('TXT_REPLAY',"Replay","Replay","Replay")
a('TXT_PAUSED',"Pausa","Pausado","In pausa")
a('TXT_PRESS_P',"Pulsa P para continuar","Aperte P para continuar","Premi P per continuare")
a('TXT_LOADINGEDITOR',"Cargando editor","Carregando editor","Caricamento editor")
a('TXT_RETURN_TO_GAME',"Volver al juego","Voltar ao jogo","Torna al gioco")
a('TXT_RESETLEVEL_MINUSONE',"Reiniciar nivel (-1 Vida)","Reiniciar nível (-1 Vida)","Riavvia livello (-1 Vita)")
a('TXT_RESETLEVEL',"Reiniciar nivel","Reiniciar nível","Riavvia livello")
a('TXT_EXITGAME_MINUSONE',"Salir (-1 Vida)","Sair do jogo (-1 Vida)","Esci dal gioco (-1 Vita)")
a('TXT_EXITGAME',"Abandonar","Sair do jogo","Esci dal gioco")
a('TXT_TIMEUP',"¡TIEMPO!","FIM DO TEMPO!","TEMPO SCADUTO!")
a('TXT_COMPLETE',"¡COMPLETADO!","COMPLETO!","COMPLETATO!")
a('TXT_WARPZONE',"¡ZONA WARP!","ZONA WARP!","ZONA WARP!")
a('TXT_OOPS',"¡UPS!","OPS!","OOPS!")
a('TXT_NEXTLEVEL',"Próximo nivel","Próximo nível","Livello succ.")
a('TXT_ENDING',"Final","Final","Finale")
a('TXT_SMALL_AMBER',"Ámbar pequeño","Âmbar pequeno","Ambra piccola")
a('TXT_MEDIUM_AMBER',"Ámbar mediano","Âmbar médio","Ambra media")
a('TXT_LARGE_AMBER',"Ámbar grande","Âmbar grande","Ambra grande")
a('TXT_TARBALLS',"Alquitranes","Bolas de piche","Palle catrame")
a('TXT_EXTRA_LIVES',"Vidas extra","Vidas extras","Vite extra")
a('TXT_SECRETS',"Secretos","Segredos","Segreti")
a('TXT_LIFE_BONUS',"Bonus vidas","Bônus de vida","Bonus vite")
a('TXT_LEVEL_POINTS',"Puntos de nivel","Pontos do nível","Punti livello")
a('TXT_GF_RESCUING_BONUS',"Bonus rescate novia:1","Bônus resgate namorada:1","Bonus salvataggio ragazza:1")
a('TXT_BOSS_POINTS',"Puntos de jefe","Pontos do chefe","Punti boss")
a('TXT_TOTAL_POINTS',"Puntos totales","Pontos totais","Punti totali")
a('TXT_LIVES',"Vidas","Vidas","Vite")
a('TXT_POINTS',"Puntos","Pontos","Punti")
a('TXT_ISLE_OF_THE',"Isla de los","Ilha dos","Isola dei")
a('TXT_DEAD',"Muertos","Mortos","Morti")
a('TXT_SATANS_LAIR',"Guarida de Satan","Covil de Satan","Covo di Satan")
a('TXT_CONTINUE',"Continuar","Continuar","Continua")
a('TXT_GAME_OVER',"FIN DEL JUEGO","FIM DE JOGO","GAME OVER")
a('TXT_NEW_VS_MODE',"Nuevo modo Vs. desbloqueado","Novo modo Vs. desbloqueado","Nuova modalità Vs sbloccata")
a('TXT_NEW_VS_LEVEL',"Niveles Vs. y dificultad desbloqueados","Novos níveis Vs. e dificuldade desbloqueados","Nuovi livelli Vs. e difficoltà sbloccati")
a('TXT_MINI_GISH_MODE',"Modo Mini Gish desbloqueado","Modo Mini Gish desbloqueado","Modalità Mini Gish sbloccata")
a('TXT_SAVEREPLAY',"Guardar replay","Salvar replay","Salva replay")
a('TXT_LEVEL',"Nivel","Nível","Livello")
a('TXT_LEVEL_HIGHSCORE',"Nivel /i Récords","Nível /i Recordes","Livello /i Record")
a('TXT_NAME',"Nombre","Nome","Nome")
a('TXT_TIME',"Tiempo","Tempo","Tempo")
a('TXT_REPLAYSAVED',"Replay guardado","Replay salvo","Replay salvato")
a('TXT_VIDEOOPTIONS',"Opciones de vídeo","Opções de vídeo","Opzioni video")
a('TXT_NONE',"Ninguno","Nenhum","Nessuno")
a('TXT_SOUND_ON',"Sonido ON","Som ON","Audio ON")
a('TXT_SOUND_OFF',"Sonido OFF","Som OFF","Audio OFF")
a('TXT_MUSIC_ON',"Música ON","Música ON","Musica ON")
a('TXT_MUSIC_OFF',"Música OFF","Música OFF","Musica OFF")
a('TXT_PICK_DATAPACK',"Elegir datapack","Escolher datapack","Scegli datapack")
a('TXT_DEBUG_OPTIONS',"Opciones debug","Opções debug","Opzioni debug")
a('TXT_PLAYER',"Jugador","Jogador","Giocatore")
a('TXT_KEY',"Tecla","Tecla","Tasto")
a('TXT_NEW_PRESET',"Nuevo preset","Novo preset","Nuovo preset")
a('TXT_DELETE_PRESET',"Borrar preset","Apagar preset","Elimina preset")
a('TXT_KEYBOARD_PRESETS',"Presets de teclado","Presets de teclado","Preset tastiera")
a('TXT_JOYSTICK_PRESETS',"Presets de mando","Presets de joystick","Preset joystick")
a('TXT_JOYSTICKS',"Mandos","Joysticks","Joystick")
a('TXT_CONNECTED',"conectados","conectados","collegati")
a('TXT_JOYSTICK',"Mando","Joystick","Joystick")
a('TXT_KEYBOARD',"Teclado","Teclado","Tastiera")
a('TXT_PLAYER1',"Jugador 1","Jogador 1","Giocatore 1")
a('TXT_MOVE_LEFT',"Izquierda","Esquerda","Sinistra")
a('TXT_BUTTON',"Botón","Botão","Pulsante")
a('TXT_AXIS',"Eje","Eixo","Asse")
a('TXT_MOVE_RIGHT',"Derecha","Direita","Destra")
a('TXT_MOVE_DOWN',"Abajo","Baixo","Giù")
a('TXT_MOVE_UP',"Arriba","Cima","Su")
a('TXT_STICK',"Pegarse","Grudar","Attaccarsi")
a('TXT_START_PAUSE',"Inicio//Pausa","Início//Pausa","Start//Pausa")
a('TXT_PLAYER2',"Jugador 2","Jogador 2","Giocatore 2")
a('TXT_APPLY',"Aplicar","Aplicar","Applica")
a('TXT_FULLSCREEN',"Pant. completa","Tela cheia","Schermo intero")
a('TXT_RESOLUTION',"Resolución","Resolução","Risoluzione")
a('TXT_COLOR',"Color","Cor","Colore")
a('TXT_JUMP',"Saltar","Pular","Saltare")
a('TXT_SLIDE',"Deslizarse","Deslizar","Scivolare")
a('TXT_HEAVY',"Pesado","Pesado","Pesante")
a('TXT_DELETE_PLAYER',"Borrar jugador","Apagar jogador","Elimina giocatore")
a('TXT_CREATE',"Crear","Criar","Crea")
a('TXT_PLAYER_INFO',"Nivel /i-/i Vidas /i Puntos /i Récord /i","Nível /i-/i Vidas /i Pontos /i Recorde /i","Livello /i-/i Vite /i Punti /i Record /i")
a('TXT_NEW_PLAYER',"/i-Nuevo jugador","/i-Novo jogador","/i-Nuovo player")
a('TXT_CHOOSE_PLAYER',"Elige jugador","Escolha jogador","Scegli giocatore")
a('TXT_ENTER_NAME',"Escribe nombre","Digite o nome","Inserisci nome")
a('TXT_DELETE_Y_N',"¿Borrar /s? (Y//N)","Apagar /s? (Y//N)","Eliminare /s? (Y//N)")
a('TXT_COLLECTION_GAME',"Juego de colección","Jogo de coleção","Gioco collezione")
a('TXT_NEW_GAME',"Nueva partida","Novo jogo","Nuova partita")
a('TXT_PRACTICE',"Práctica","Prática","Pratica")
a('TXT_SINGLE_LEVEL',"Nivel suelto","Nível único","Livello singolo")
a('TXT_NEW_LEVEL',"Nuevo nivel","Novo nível","Nuovo livello")
a('TXT_EASY',"Fácil","Fácil","Facile")
a('TXT_NORMAL',"Normal","Normal","Normale")
a('TXT_HARD',"Difícil","Difícil","Difficile")
a('TXT_LUDICROUS',"Absurdo","Absurdo","Assurdo")
a('TXT_MINI_GISH',"Mini Gish","Mini Gish","Mini Gish")
a('TXT_HIGH_SCORE',"Récords","Recordes","Record")
a('TXT_COLLECTION_MODE',"Modo colección","Modo coleção","Modalità collezione")
a('TXT_SELECT_DIFFICULTY',"Elige dificultad","Escolha dificuldade","Scegli difficoltà")
a('TXT_CHANGE_PLAYERS',"Cambiar jugadores","Trocar jogadores","Cambia giocatori")
a('TXT_PLAY_REPLAY',"Ver replay","Ver replay","Vedi replay")
a('TXT_FILENAME',"Archivo","Arquivo","File")
a('TXT_REPLAY_MODE',"Modo replay","Modo replay","Modalità replay")
a('TXT_LEVEL_NAME',"Nombre nivel","Nome do nível","Nome livello")
a('TXT_PLAYER3',"Jugador 3","Jogador 3","Giocatore 3")
a('TXT_PLAYER4',"Jugador 4","Jogador 4","Giocatore 4")
a('TXT_4_PLAYER',"4 jugadores","4 jogadores","4 giocatori")
a('TXT_CANCEL',"Cancelar","Cancelar","Annulla")
a('TXT_CUSTOM_LEVELS',"Niveles propios","Níveis próprios","Livelli custom")
a('TXT_LOAD_LEVEL',"Cargar nivel","Carregar nível","Carica livello")
a('TXT_LOAD_LEVEL_OK',"¡Nivel cargado!","Nível carregado!","Livello caricato!")
a('TXT_LOAD_LEVEL_UNKNOWN',"Nivel no cargado :(","Nível não carregado :(","Livello non caricato :(")
a('TXT_LOAD_LEVEL_FILEERROR',"Falta el archivo del nivel","Arquivo não encontrado","File livello non trovato")
a('TXT_LOAD_LEVEL_TOO_MANY_OBJECTS',"Nivel con demasiados objetos","Nível com objetos demais","Il livello ha troppi oggetti")
a('TXT_LOAD_LEVEL_TOO_MANY_ROPES',"Nivel con demasiadas cuerdas","Nível com cordas demais","Il livello ha troppe corde")
a('TXT_LOAD_LEVEL_TEXTURE_SIZEX_TOO_BIG',"Textura del nivel demasiado grande (sizex)","Textura do nível grande demais (sizex)","Texture del livello troppo grande (sizex)")
a('TXT_LOAD_LEVEL_TOO_MANY_BLOCK_LINES',"Nivel con demasiadas líneas","Nível com linhas de bloco demais","Troppe linee di blocchi nel livello")
a('TXT_PAGE_UP',"Página arriba","Página acima","Pagina su")
a('TXT_PAGE_DOWN',"Página abajo","Página abaixo","Pagina giù")
a('TXT_PLAY_CAMPAIGN',"Jugar campaña","Jogar campanha","Gioca campagna")
a('TXT_PLAYER_INFO_MAPPACK',"Nivel /s Vidas /i Puntos /i Récord /i","Nível /s Vidas /i Pontos /i Recorde /i","Livello /s Vite /i Punti /i Record /i")

OTHER={'TXT_NUMOFPLAYERS','TXT_PRESS_JUMP_BUTTON','TXT_PRESS_HEAVY_BUTTON','TXT_PRESS_RIGHT_CLICK_TO_LEAVE','TXT_PRESS_DELETE_TO_LEAVE','TXT_TOO_FEW_PlAYERS','TXT_ADDITIONAL_DIALOG','TXT_ADDITIONAL_CONTENT','TXT_PRESS_P','TXT_GF_RESCUING_BONUS','TXT_NEW_VS_MODE','TXT_NEW_VS_LEVEL','TXT_MINI_GISH_MODE','TXT_LEVEL_HIGHSCORE','TXT_PLAYER_INFO','TXT_PLAYER_INFO_MAPPACK','TXT_DELETE_Y_N','TXT_LOAD_LEVEL_FILEERROR','TXT_LOAD_LEVEL_UNKNOWN','TXT_LOAD_LEVEL_TOO_MANY_OBJECTS','TXT_LOAD_LEVEL_TOO_MANY_ROPES','TXT_LOAD_LEVEL_TEXTURE_SIZEX_TOO_BIG','TXT_LOAD_LEVEL_TOO_MANY_BLOCK_LINES','TXT_LOAD_LEVEL_OK','TXT_RESETLEVEL_MINUSONE','TXT_EXITGAME_MINUSONE'}
SKIPSEC={'editor.c','objedit.c','ropeedit.c'}
SKIPNAME={'TXT_SAVE','TXT_LOAD','TXT_SETUP','TXT_CAMPAIGN_EDITOR','TXT_LEVEL_EDITOR','TXT_ADD_LEVEL','TXT_DELETE_LEVEL','TXT_LOAD_TILESET','TXT_LOAD_TEXTURE','TXT_NUMOFROPES','TXT_TEXTURENUM','TXT_OPENGLINFO','TXT_16BIT','TXT_32BIT','TXT_GISHUSES','TXT_LEFT_ARROW','TXT_RIGHT_ARROW','TXT_COPYRIGHT','TXT_JOY1','TXT_JOY2','TXT_JOY3','TXT_JOY4'}

ph=re.compile(r'//|/[iIsufcx]')
ALLOWED=set(chr(c) for c in range(32,127))|set('áéíóúàèìòùâêôãõçñü¿¡ÁÉÍÓÚÀÈÌÒÙÂÊÔÃÕÇÑÜ')
def parse_c(lit):
    # lit is inside quotes; return list of tokens to check; keep raw
    return lit
entries=[]; seen={}; dups=[]; sec=''; errors=[]
for ln in open(SRC,encoding='utf-8',errors='replace'):
    m=re.match(r'\s*//(\w+\.c)\s*$',ln)
    if m: sec=m.group(1); continue
    m=re.match(r'\s*#define\s+(\w+)\s+"(.*)"\s*$',ln.rstrip('\n'))
    if not m: continue
    name,eng=m.group(1),m.group(2)
    if sec in SKIPSEC or name in SKIPNAME or name.startswith('TXT_debug_'): continue
    if not re.search(r'[A-Za-z0-9]',eng): continue
    mb=re.match(r'(TXT_(?:DIALOG\d+|TUTORIAL|ENDING|ENDING_BAD)_LINE)(\d+)$',name)
    if mb:
        pre,n=mb.group(1),int(mb.group(2))
        tr=tuple(B[pre][i][n-1] for i in range(3))
        kind='block'
    else:
        if name not in S: errors.append('MISSING '+name); continue
        tr=S[name]; kind='single'
    tr=tuple(t.strip('\n') for t in tr)
    # block lines: preserve leading space for menu markers only
    if kind=='block':
        tr=tuple((t if t[:1]==' ' and eng[:1]==' ' else t.strip() if not eng.startswith(' ') else t) for t in tr)
        tr=tuple(t if t!=' ' else '' for t in tr)
    if eng in seen:
        if seen[eng]!=tr: errors.append('DUP CONFLICT '+eng+' '+str(seen[eng])+' '+str(tr))
        dups.append((name,eng)); continue
    seen[eng]=tr
    # limits
    for i,t in enumerate(tr):
        tag=('ES','PT','IT')[i]
        if kind=='block':
            if pre.startswith('TXT_DIALOG'): lim=max(len(eng),22)
            else: lim=max(len(eng),34)
        else:
            lim=max(len(eng)+6,14) if name in OTHER else max(len(eng)+4,14)
        if len(t)>lim: errors.append(f'LEN {tag} {name} {len(t)}>{lim}: {t!r}')
        if [x for x in ph.findall(t)]!=[x for x in ph.findall(eng)]: errors.append(f'PH {tag} {name}: {t!r}')
        bad=[c for c in t if c not in ALLOWED]
        if bad: errors.append(f'CHAR {tag} {name} {bad}')
        if '"' in t or '\\' in t: errors.append(f'QUOTE {tag} {name}')
        if t=='' and kind=='single': errors.append(f'EMPTY {tag} {name}')
        if eng[:1] in '* ' and eng[:1] and kind=='block' and name.startswith('TXT_DIALOG12') and t[:1]!=eng[:1]: errors.append(f'MARK {tag} {name} {t!r}')
    entries.append((sec,name,eng,tr))
# blank-in-middle check for blocks
import itertools
for pre,idx in B.items():
    pass
with open(OUT,'w',encoding='utf-8') as f:
    cur=None
    for sec_,name,eng,tr in entries:
        if sec_!=cur:
            f.write(f'// {sec_}\n'); cur=sec_
        f.write('{"%s", "%s", "%s", "%s"},\n'%(eng,*tr))
print('entries',len(entries)); print('dups',dups)
for e in errors: print(e)
