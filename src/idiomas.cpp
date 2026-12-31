// Textos del menu en seis idiomas. La clave es el texto en espanol, tal como aparece en el codigo:
// TR("Volver") devuelve "Back", "Voltar"... segun el idioma elegido. "{}" se rellena con rellena().
// Para corregir una traduccion basta con cambiar su columna; para otro idioma, anadir una columna y
// una fila en kIdiomas.
#include "base.h"
#include <cstdio>
#include <string_view>
#include <unordered_map>

const Idioma kIdiomas[N_IDIOMAS] = {
    {"es", "Español", "Elige tu idioma"}, {"en", "English", "Choose your language"}, {"pt", "Português", "Escolha o seu idioma"},
    {"zh", "中文", "选择语言"}, {"ja", "日本語", "言語を選択"}, {"ru", "Русский", "Выберите язык"},
};

static const char* const kTextos[][N_IDIOMAS] = {
    {"Interfaz", "Menu style", "Estilo do menu", "菜单风格", "メニューのスタイル", "Стиль меню"},
    {"A abre el selector, con Puppy incluido. También: mantén SELECT y pulsa X", "A opens the picker, Puppy included. Or hold SELECT and press X", "A abre o seletor, com o Puppy incluído. Ou segure SELECT e aperte X", "按 A 打开选择器（含 Puppy）。也可按住 SELECT 再按 X", "Aで選択画面（Puppyも選べます）。SELECTを押しながらXでも可", "A — выбор стиля, включая Puppy. Или удерживайте SELECT и нажмите X"},
    {"Idioma", "Language", "Idioma", "语言", "言語", "Язык"},
    {"Tema", "Theme", "Tema", "主题", "テーマ", "Тема"},
    {"Oscuro", "Dark", "Escuro", "深色", "ダーク", "Тёмная"},
    {"Claro", "Light", "Claro", "浅色", "ライト", "Светлая"},
    {"Color", "Color", "Cor", "颜色", "カラー", "Цвет"},
    {"Fondo animado", "Animated background", "Fundo animado", "动态背景", "背景アニメーション", "Анимация фона"},
    {"Sí", "Yes", "Sim", "开", "オン", "Да"},
    {"No", "No", "Não", "关", "オフ", "Нет"},
    {"Bajo", "Low", "Baixo", "低", "小", "Тихо"},
    {"Medio", "Medium", "Médio", "中", "中", "Средне"},
    {"Al encender, abrir", "Open at startup", "Ao ligar, abrir", "开机时打开", "起動時に開く", "При включении"},
    {"Recientes", "Recent", "Recentes", "最近", "最近", "Недавние"},
    {"Biblioteca", "Library", "Biblioteca", "游戏库", "ライブラリ", "Библиотека"},
    {"Biblioteca: ports, apps y consolas. Recientes: los últimos ports y apps", "Library: ports, apps and consoles. Recent: the latest ports and apps", "Biblioteca: ports, apps e consoles. Recentes: os últimos ports e apps", "游戏库：移植游戏、应用和主机。最近：最近打开的移植游戏和应用", "ライブラリ：移植作、アプリ、ゲーム機。最近：最近開いた移植作とアプリ", "Библиотека: порты, приложения и консоли. Недавние: последние порты и приложения"},
    {"Sonidos del menú", "Menu sounds", "Sons do menu", "菜单音效", "メニューの効果音", "Звуки меню"},
    {"Según el estilo ({})", "Set by style ({})", "Conforme o estilo ({})", "随风格（{}）", "スタイルに合わせる（{}）", "Как в стиле ({})"},
    {"Cada estilo tiene los suyos. No suenan dentro de los juegos", "Each style has its own. They never play inside games", "Cada estilo tem os seus. Não tocam dentro dos jogos", "每种风格都有自己的音效，游戏中不会播放", "スタイルごとに異なります。ゲーム中は鳴りません", "У каждого стиля свои. В играх не звучат"},
    {"Brillo", "Brightness", "Brilho", "亮度", "明るさ", "Яркость"},
    {"Volumen", "Volume", "Volume", "音量", "音量", "Громкость"},
    {"Actualizar biblioteca", "Refresh library", "Atualizar biblioteca", "刷新游戏库", "ライブラリを更新", "Обновить библиотеку"},
    {"Lectura incompleta", "Incomplete read", "Leitura incompleta", "读取不完整", "読み込み不完全", "Прочитано не всё"},
    {"Vuelve a leer la tarjeta. Se hace sola al arrancar, al volver de un juego y si cambia algo", "Reads the card again. Automatic at startup, after a game and when files change", "Lê o cartão de novo. Automático ao ligar, ao sair de um jogo e se algo mudar", "重新读取存储卡。开机、退出游戏或文件变化时会自动进行", "カードを再読み込み。起動時、ゲーム終了時、変更時は自動", "Перечитать карту. Само — при запуске, после игры и при изменениях"},
    {"Controles", "Controls", "Controles", "按键说明", "操作方法", "Управление"},
    {"Botones del menú y combinaciones", "Menu buttons and shortcuts", "Botões do menu e combinações", "菜单按键与组合键", "メニューのボタンと組み合わせ", "Кнопки меню и сочетания"},
    {"Mostrar FPS", "Show FPS", "Mostrar FPS", "显示 FPS", "FPSを表示", "Показывать FPS"},
    {"Cuadros por segundo y órdenes de dibujo, en una esquina. Para medir la fluidez", "Frames per second and draw calls, in a corner. To measure smoothness", "Quadros por segundo e chamadas de desenho, num canto. Para medir a fluidez", "在角落显示帧率和绘制次数，用于检查流畅度", "画面の隅にフレームレートと描画回数を表示します", "Кадры в секунду и число отрисовок в углу экрана. Для проверки плавности"},
    {"Ajustes del sistema", "System settings", "Ajustes do sistema", "系统设置", "システム設定", "Настройки системы"},
    {"Reiniciar", "Restart", "Reiniciar", "重启", "再起動", "Перезагрузить"},
    {"Apagar", "Power off", "Desligar", "关机", "電源を切る", "Выключить"},
    {"Acerca de", "About", "Sobre", "关于", "このソフトについて", "О программе"},
    {"Ajustes", "Settings", "Ajustes", "设置", "設定", "Настройки"},
    {"Volver", "Back", "Voltar", "返回", "戻る", "Назад"},
    {"Elegir", "Select", "Escolher", "选择", "決定", "Выбрать"},
    {"¿Reiniciar la consola?", "Restart the console?", "Reiniciar o console?", "要重启主机吗？", "本体を再起動しますか？", "Перезагрузить консоль?"},
    {"¿Apagar la consola?", "Power off the console?", "Desligar o console?", "要关闭主机吗？", "本体の電源を切りますか？", "Выключить консоль?"},
    {"Cancelar", "Cancel", "Cancelar", "取消", "キャンセル", "Отмена"},
    {"No se pudo guardar: tarjeta llena o protegida", "Couldn't save: card full or write-protected", "Não foi possível salvar: cartão cheio ou protegido", "无法保存：存储卡已满或写保护", "保存できません：カードの空きがないか書き込み禁止です", "Не удалось сохранить: карта заполнена или защищена"},
    {"Cruceta", "D-pad", "Direcional", "方向键", "十字キー", "Крестовина"},
    {"Abrir el juego o elegir", "Open the game or select", "Abrir o jogo ou escolher", "打开游戏或确定", "ゲームを開く／決定", "Открыть игру или выбрать"},
    {"Volver; en una lista, ir al principio", "Back; in a list, go to the top", "Voltar; numa lista, ir ao início", "返回；在列表中回到开头", "戻る（リストでは先頭へ）", "Назад; в списке — в начало"},
    {"Marcar o quitar favorito", "Add or remove favorite", "Marcar ou tirar favorito", "添加或移除收藏", "お気に入りに追加／解除", "Добавить или убрать из избранного"},
    {"Opciones del juego", "Game options", "Opções do jogo", "游戏选项", "ゲームのオプション", "Опции игры"},
    {"Cambiar de interfaz: mantén SELECT y pulsa X", "Change style: hold SELECT and press X", "Trocar de estilo: segure SELECT e aperte X", "切换风格：按住 SELECT 再按 X", "スタイル変更：SELECTを押しながらX", "Сменить стиль: держите SELECT, нажмите X"},
    {"Cerrar el juego y volver al menú", "Close the game and return to the menu", "Fechar o jogo e voltar ao menu", "关闭游戏并返回菜单", "ゲームを終了してメニューに戻る", "Закрыть игру и вернуться в меню"},
    {"Cerrar el juego; en el menú, volver a Puppy", "Close the game; in the menu, back to Puppy", "Fechar o jogo; no menu, voltar ao Puppy", "关闭游戏；在菜单中返回 Puppy", "ゲームを終了（メニューではPuppyに戻る）", "Закрыть игру; в меню — назад в Puppy"},
    {"FN+ABAJO", "FN+DOWN", "FN+BAIXO", "FN+下", "FN+下", "FN+ВНИЗ"},
    {"Altavoz o audífonos", "Speaker or headphones", "Alto-falante ou fones", "扬声器或耳机", "スピーカー／ヘッドホン", "Динамик или наушники"},
    {"Al encender: abrir Puppy por esta vez", "At startup: open Puppy this time only", "Ao ligar: abrir o Puppy só desta vez", "开机时：仅此一次打开 Puppy", "起動時：今回だけPuppyを開く", "При включении: разово открыть Puppy"},
    {"DEL SISTEMA (goodluckOS)", "SYSTEM (goodluckOS)", "DO SISTEMA (goodluckOS)", "系统 (goodluckOS)", "システム (goodluckOS)", "СИСТЕМА (goodluckOS)"},
    {"Puppy (original)", "Puppy (original)", "Puppy (original)", "Puppy（原版）", "Puppy（標準）", "Puppy (исходный)"},
    {"El lanzador que trae goodluckOS, tal como venía", "The launcher that comes with goodluckOS, unchanged", "O launcher que vem com o goodluckOS, sem mudanças", "goodluckOS 自带的启动器，保持原样", "goodluckOS標準のランチャー（変更なし）", "Стандартное меню goodluckOS без изменений"},
    {"Elige tu interfaz", "Choose your menu style", "Escolha o estilo do menu", "选择菜单风格", "メニューのスタイルを選択", "Выберите стиль меню"},
    {"Para cambiarla después: Ajustes, o mantén SELECT y pulsa X", "To change it later: Settings, or hold SELECT and press X", "Para mudar depois: Ajustes, ou segure SELECT e aperte X", "以后可在设置中更改，或按住 SELECT 再按 X", "後で変更：設定、またはSELECTを押しながらX", "Сменить позже: в настройках или SELECT + X"},
    {"EN USO", "IN USE", "EM USO", "使用中", "使用中", "ВЫБРАН"},
    {"{} de {}", "{} of {}", "{} de {}", "{} / {}", "{} / {}", "{} из {}"},
    {"Hay más abajo", "More below", "Há mais abaixo", "下方还有", "下に続きます", "Ниже есть ещё"},
    {"Hay más arriba", "More above", "Há mais acima", "上方还有", "上に続きます", "Выше есть ещё"},
    {"Ya no se abrirá al encender", "It will no longer open at startup", "Não abrirá mais ao ligar", "开机时不再自动打开", "起動時に開かなくなりました", "Больше не откроется при включении"},
    {"Se abrirá al encender la consola", "It will open when the console starts", "Abrirá ao ligar o console", "开机时将自动打开", "起動時に自動で開きます", "Откроется при включении консоли"},
    {"Apagando…", "Powering off…", "Desligando…", "正在关机…", "電源を切っています…", "Выключение…"},
    {"Reiniciando…", "Restarting…", "Reiniciando…", "正在重启…", "再起動しています…", "Перезагрузка…"},
    {"Abriendo", "Opening", "Abrindo", "正在打开", "起動中", "Открывается"},
    {"No se pudo leer la tarjeta. Se conserva la lista anterior", "Couldn't read the card. Keeping the previous list", "Não foi possível ler o cartão. A lista anterior foi mantida", "无法读取存储卡，保留之前的列表", "カードを読み込めません。前のリストを表示します", "Не удалось прочитать карту. Оставлен прежний список"},
    {"Biblioteca incompleta: no se pudo leer parte de la tarjeta", "Incomplete library: part of the card couldn't be read", "Biblioteca incompleta: parte do cartão não pôde ser lida", "游戏库不完整：存储卡部分内容无法读取", "ライブラリが不完全です：カードの一部を読めません", "Библиотека неполная: часть карты не читается"},
    {"Biblioteca actualizada: {}", "Library refreshed: {}", "Biblioteca atualizada: {}", "游戏库已刷新：{}", "ライブラリを更新しました：{}", "Библиотека обновлена: {}"},
    {"Quitado de favoritos", "Removed from favorites", "Removido dos favoritos", "已从收藏中移除", "お気に入りから外しました", "Убрано из избранного"},
    {"Añadido a favoritos", "Added to favorites", "Adicionado aos favoritos", "已添加到收藏", "お気に入りに追加しました", "Добавлено в избранное"},
    {"Quitar de favoritos", "Remove from favorites", "Tirar dos favoritos", "从收藏中移除", "お気に入りから外す", "Убрать из избранного"},
    {"Añadir a favoritos", "Add to favorites", "Adicionar aos favoritos", "添加到收藏", "お気に入りに追加", "Добавить в избранное"},
    {"No abrir al encender", "Don't open at startup", "Não abrir ao ligar", "开机时不打开", "起動時に開かない", "Не открывать при включении"},
    {"Abrir al encender la consola", "Open when the console starts", "Abrir ao ligar o console", "开机时自动打开", "起動時に自動で開く", "Открывать при включении"},
    {"Energía", "Power", "Energia", "电源", "電源", "Питание"},
    {"Apagar la consola", "Power off the console", "Desligar o console", "关闭主机", "本体の電源を切る", "Выключить консоль"},
    {"No se pudo abrir", "Couldn't open it", "Não foi possível abrir", "无法打开", "開けませんでした", "Не удалось открыть"},
    {"Favorito", "Favorite", "Favorito", "收藏", "お気に入り", "Избранное"},
    {"Opciones", "Options", "Opções", "选项", "オプション", "Опции"},
    {"Abrir", "Open", "Abrir", "打开", "開く", "Открыть"},
    {"Pág. {} / {}", "Page {} / {}", "Pág. {} / {}", "第 {} / {} 页", "{} / {} ページ", "Стр. {} / {}"},
    {"Azul", "Blue", "Azul", "蓝色", "ブルー", "Синий"},
    {"Violeta", "Purple", "Violeta", "紫色", "パープル", "Фиолетовый"},
    {"Verde", "Green", "Verde", "绿色", "グリーン", "Зелёный"},
    {"Rojo", "Red", "Vermelho", "红色", "レッド", "Красный"},
    {"Naranja", "Orange", "Laranja", "橙色", "オレンジ", "Оранжевый"},
    {"Turquesa", "Turquoise", "Turquesa", "青绿色", "ターコイズ", "Бирюзовый"},
    {"Rosa", "Pink", "Rosa", "粉色", "ピンク", "Розовый"},
    {"Gris", "Gray", "Cinza", "灰色", "グレー", "Серый"},
    {"Aquí saldrán tus últimos ports y apps", "Your latest ports and apps go here", "Seus últimos ports e apps ficam aqui", "最近打开的移植游戏和应用显示在这里", "最近開いた移植作とアプリを表示します", "Здесь будут последние порты и приложения"},
    {"Marca juegos con X para tenerlos aquí", "Press X on a game to keep it here", "Marque jogos com X para tê-los aqui", "在游戏上按 X 即可收藏到这里", "ゲームでXを押すとここに追加されます", "Нажмите X на игре, чтобы добавить её сюда"},
    {"No hay nada en esta categoría", "There is nothing in this category", "Não há nada nesta categoria", "此分类中没有内容", "このカテゴリーには何もありません", "В этой категории пусто"},
    {"JUGAR", "PLAY", "JOGAR", "开始游戏", "プレイ", "ИГРАТЬ"},
    {"Consolas", "Consoles", "Consoles", "主机", "ゲーム機", "Консоли"},
    {"ABRIR", "OPEN", "ABRIR", "打开", "開く", "ОТКРЫТЬ"},
    {"Buscar", "Search", "Buscar", "搜索", "検索", "Поиск"},
    {"Buscar un juego", "Search for a game", "Buscar um jogo", "搜索游戏", "ゲームを検索", "Найти игру"},
    {"Buscar un juego por su nombre", "Search for a game by name", "Buscar um jogo pelo nome", "按名称搜索游戏", "ゲームを名前で検索", "Найти игру по названию"},
    {"Escribe un nombre", "Type a name", "Digite um nome", "输入名称", "名前を入力", "Введите название"},
    {"Busca en todos tus juegos y apps", "Search all your games and apps", "Busque em todos os seus jogos e apps", "搜索所有游戏和应用", "すべてのゲームとアプリから検索", "Поиск по всем играм и приложениям"},
    {"No hay ningún juego con ese nombre", "No game has that name", "Nenhum jogo com esse nome", "没有找到该名称的游戏", "該当するゲームはありません", "Игр с таким названием нет"},
    {"Ese juego ya no está en la tarjeta", "That game is no longer on the card", "Esse jogo não está mais no cartão", "该游戏已不在存储卡中", "このゲームはカードにありません", "Этой игры больше нет на карте"},
    {"Escribir", "Type", "Digitar", "输入", "入力", "Ввод"},
    {"Borrar", "Delete", "Apagar", "删除", "削除", "Стереть"},
    {"Espacio", "Space", "Espaço", "空格", "空白", "Пробел"},
    {"Resultados", "Results", "Resultados", "结果", "結果", "Результаты"},
    {"Teclado", "Keyboard", "Teclado", "键盘", "キーボード", "Клавиатура"},
    {"Salir", "Exit", "Sair", "退出", "閉じる", "Выйти"},
    {"Todas las consolas", "All consoles", "Todos os consoles", "全部主机", "すべてのゲーム機", "Все консоли"},
    {"Favoritos", "Favorites", "Favoritos", "收藏", "お気に入り", "Избранное"},
    {"Ver todo", "See all", "Ver tudo", "查看全部", "すべて見る", "Показать все"},
    {"Todos los juegos de {}", "All games in {}", "Todos os jogos de {}", "{}：全部游戏", "{}：すべてのゲーム", "Все игры: {}"},
    {"Juegos", "Games", "Jogos", "游戏", "ゲーム", "Игры"},
    {"Apps", "Apps", "Apps", "应用", "アプリ", "Приложения"},
    {"Sistema", "System", "Sistema", "系统", "システム", "Система"},
    {"Todo", "All", "Tudo", "全部", "すべて", "Все"},
    {"Interfaz, colores, brillo, volumen y controles", "Style, language, brightness, volume and controls", "Estilo, idioma, brilho, volume e controles", "风格、语言、亮度、音量和按键", "スタイル、言語、明るさ、音量、操作", "Стиль, язык, яркость, громкость и управление"},
    {"Reinicia la consola", "Restarts the console", "Reinicia o console", "重新启动主机", "本体を再起動します", "Перезагружает консоль"},
    {"Apaga la consola", "Powers off the console", "Desliga o console", "关闭主机电源", "本体の電源を切ります", "Выключает консоль"},
    {"Expulsar TF-2", "Eject TF-2", "Ejetar TF-2", "弹出 TF-2", "TF-2を取り出す", "Извлечь TF-2"},
    {"Expulsa la tarjeta de la ranura TF-2", "Ejects the card in the TF-2 slot", "Ejeta o cartão do slot TF-2", "弹出 TF-2 卡槽中的存储卡", "TF-2スロットのカードを取り出します", "Извлекает карту из слота TF-2"},
    {"Brillo, volumen y demás opciones de goodluckOS", "Brightness, volume and other goodluckOS options", "Brilho, volume e outras opções do goodluckOS", "亮度、音量及其他 goodluckOS 选项", "明るさ、音量などgoodluckOSの設定", "Яркость, громкость и другие опции goodluckOS"},
    {"Instalador de apps", "App installer", "Instalador de apps", "应用安装器", "アプリのインストール", "Установка приложений"},
    {"Instala o quita apps desde la carpeta apps", "Installs or removes apps from the apps folder", "Instala ou remove apps da pasta apps", "从 apps 文件夹安装或移除应用", "appsフォルダのアプリを追加・削除します", "Ставит и удаляет приложения из папки apps"},
    {"Ampliar HOME", "Resize HOME", "Ampliar HOME", "扩展 HOME", "HOMEを拡張", "Расширить HOME"},
    {"Cambia el tamaño de la partición HOME", "Changes the size of the HOME partition", "Muda o tamanho da partição HOME", "更改 HOME 分区的大小", "HOMEパーティションのサイズを変更します", "Меняет размер раздела HOME"},
    {"Guía de uso", "User guide", "Guia de uso", "使用指南", "ユーザーガイド", "Руководство"},
    {"Cómo usar goodluckOS (en inglés)", "How to use goodluckOS", "Como usar o goodluckOS (em inglês)", "goodluckOS 使用说明（英文）", "goodluckOSの使い方（英語）", "Как работает goodluckOS (на английском)"},
    {"Créditos", "Credits", "Créditos", "制作人员", "クレジット", "Авторы"},
    {"Quién hizo goodluckOS", "Who made goodluckOS", "Quem fez o goodluckOS", "goodluckOS 的制作者", "goodluckOSの制作者", "Кто сделал goodluckOS"},
    {"Registro de la última app", "Last app log", "Registro do último app", "上次应用的日志", "直前のアプリのログ", "Журнал последнего приложения"},
    {"Lo que escribió la última app al ejecutarse", "What the last app printed while running", "O que o último app escreveu ao rodar", "上一个应用运行时的输出", "直前のアプリが出力した内容", "Что вывело последнее приложение"},
    {"Procesos", "Processes", "Processos", "进程", "プロセス", "Процессы"},
    {"Procesos en marcha (top)", "Running processes (top)", "Processos em execução (top)", "正在运行的进程 (top)", "実行中のプロセス (top)", "Запущенные процессы (top)"},
    {"Mezclador de sonido", "Sound mixer", "Mixer de som", "混音器", "サウンドミキサー", "Микшер"},
    {"Ajustes de sonido (alsamixer)", "Sound settings (alsamixer)", "Ajustes de som (alsamixer)", "声音设置 (alsamixer)", "サウンド設定 (alsamixer)", "Настройки звука (alsamixer)"},
    {"Registro del núcleo", "Kernel log", "Registro do kernel", "内核日志", "カーネルログ", "Журнал ядра"},
    {"Mensajes del núcleo", "Kernel messages", "Mensagens do kernel", "内核消息", "カーネルのメッセージ", "Сообщения ядра"},
    {"Almacenamiento", "Storage", "Armazenamento", "存储", "ストレージ", "Накопители"},
    {"Tarjetas y particiones conectadas", "Connected cards and partitions", "Cartões e partições conectados", "已连接的存储卡和分区", "接続中のカードとパーティション", "Подключённые карты и разделы"},
    {"Estilo PlayStation", "PlayStation style", "Estilo PlayStation", "PlayStation 风格", "PlayStation風", "Стиль PlayStation"},
    {"Estilo Switch", "Switch style", "Estilo Switch", "Switch 风格", "Switch風", "Стиль Switch"},
    {"Estilo Xbox 360", "Xbox 360 style", "Estilo Xbox 360", "Xbox 360 风格", "Xbox 360風", "Стиль Xbox 360"},
    {"Estilo Xbox clásica", "Classic Xbox style", "Estilo Xbox clássico", "初代 Xbox 风格", "初代Xbox風", "Стиль первой Xbox"},
    {"Estilo Xbox Series", "Xbox Series style", "Estilo Xbox Series", "Xbox Series 风格", "Xbox Series風", "Стиль Xbox Series"},
    {"Estilo Nintendo DS", "Nintendo DS style", "Estilo Nintendo DS", "Nintendo DS 风格", "ニンテンドーDS風", "Стиль Nintendo DS"},
    {"Estilo Wii", "Wii style", "Estilo Wii", "Wii 风格", "Wii風", "Стиль Wii"},
    {"Estilo Steam", "Steam style", "Estilo Steam", "Steam 风格", "Steam風", "Стиль Steam"},
    {"Barra de categorías, lista vertical y fondo de ondas", "Category bar, vertical list and wave background", "Barra de categorias, lista vertical e fundo de ondas", "分类栏、纵向列表和波浪背景", "カテゴリーバー、縦のリスト、波の背景", "Полоса категорий, список и фон с волнами"},
    {"Mosaicos grandes, botones redondos, tema claro u oscuro", "Large tiles, round buttons, light or dark theme", "Blocos grandes, botões redondos, tema claro ou escuro", "大图块、圆形按钮、浅色或深色主题", "大きなタイル、丸いボタン、明暗テーマ", "Крупные плитки, круглые кнопки, две темы"},
    {"Paneles que se deslizan con tarjetas en fila", "Sliding panels with a row of cards", "Painéis que deslizam com cartões em fila", "滑动面板与横排卡片", "スライドするパネルとカードの列", "Сдвигающиеся панели с рядом карточек"},
    {"Verde oscuro, esfera luminosa y lista en curva", "Dark green, glowing orb and curved list", "Verde-escuro, esfera luminosa e lista em curva", "深绿色、发光球体和弧形列表", "ダークグリーン、光る球体、曲線のリスト", "Тёмно-зелёный, светящаяся сфера, список дугой"},
    {"El juego elegido de fondo, fila de juegos y tarjetas de categorías", "Selected game as background, game row, category cards", "O jogo escolhido ao fundo, fila de jogos e cartões", "以所选游戏为背景，横排游戏和分类卡片", "選んだゲームが背景、ゲームの列とカテゴリーカード", "Выбранная игра на фоне, ряд игр, карточки категорий"},
    {"Dos pantallas: detalles arriba, elección abajo", "Two screens: details above, games below", "Duas telas: detalhes em cima, escolha embaixo", "双屏：上方详情，下方选择", "2画面：上に詳細、下で選択", "Два экрана: сверху описание, снизу выбор"},
    {"Rejilla clara de canales por páginas y barra con reloj", "Light grid of channels in pages and a clock bar", "Grade clara de canais em páginas e barra com relógio", "分页的浅色频道网格和时钟栏", "明るいチャンネル一覧と時計バー", "Светлая сетка каналов и панель с часами"},
    {"Azul oscuro, juego destacado, estante y menú lateral", "Dark blue, featured game, shelf and side menu", "Azul-escuro, jogo em destaque, estante e menu lateral", "深蓝色、精选游戏、书架和侧边菜单", "濃い青、注目ゲーム、棚、サイドメニュー", "Тёмно-синий, крупная игра, полка, меню сбоку"},
    {"Saltar 10 juegos", "Skip 10 games", "Pular 10 jogos", "跳过 10 个游戏", "10本ずつ移動", "Пропустить 10 игр"},
    {"Categoría anterior / siguiente", "Previous / next category", "Categoria anterior / seguinte", "上一个 / 下一个分类", "前／次のカテゴリー", "Предыдущая / следующая категория"},
    {"Lados: categoría. Arriba y abajo: juego", "Left/right: category. Up/down: game", "Lados: categoria. Cima e baixo: jogo", "左右：分类。上下：游戏", "左右：カテゴリー　上下：ゲーム", "Вбок: категория. Вверх/вниз: игра"},
    {"Moverse por mosaicos y botones", "Move between tiles and buttons", "Mover-se por blocos e botões", "在图块和按钮间移动", "タイルとボタンの間を移動", "Перемещение по плиткам и кнопкам"},
    {"Arriba y abajo: sección. Lados: tarjeta", "Up/down: section. Left/right: card", "Cima e baixo: seção. Lados: cartão", "上下：分区。左右：卡片", "上下：セクション　左右：カード", "Вверх/вниз: раздел. Вбок: карточка"},
    {"Lados: sección. Arriba y abajo: juego", "Left/right: section. Up/down: game", "Lados: seção. Cima e baixo: jogo", "左右：分区。上下：游戏", "左右：セクション　上下：ゲーム", "Вбок: раздел. Вверх/вниз: игра"},
    {"Lados: juego. Abajo: categorías. Arriba: accesos", "Left/right: game. Down: categories. Up: shortcuts", "Lados: jogo. Baixo: categorias. Cima: atalhos", "左右：游戏。下：分类。上：快捷按钮", "左右：ゲーム　下：カテゴリー　上：ショートカット", "Вбок: игра. Вниз: категории. Вверх: кнопки"},
    {"Moverse por la rejilla de abajo", "Move around the grid below", "Mover-se pela grade de baixo", "在下方网格中移动", "下の一覧を移動", "Перемещение по нижней сетке"},
    {"Moverse por los canales; pasa de página sola", "Move between channels; pages turn by themselves", "Mover-se pelos canais; muda de página sozinha", "在频道间移动，自动翻页", "チャンネルを移動（ページは自動で切り替え）", "По каналам; страницы листаются сами"},
    {"Arriba y abajo: categoría. Lados: juego", "Up/down: category. Left/right: game", "Cima e baixo: categoria. Lados: jogo", "上下：分类。左右：游戏", "上下：カテゴリー　左右：ゲーム", "Вверх/вниз: категория. Вбок: игра"},
};

int idiomaDe(const std::string& id) {
    for (int i = 0; i < N_IDIOMAS; ++i) if (id == kIdiomas[i].id) return i;
    return -1;
}

const char* TR(const char* es) {
    int i = estado::aj.idioma;
    if (i <= 0 || i >= N_IDIOMAS) return es;
    static const std::unordered_map<std::string_view, int> indice = [] {
        std::unordered_map<std::string_view, int> m;
        for (int k = 0; k < (int)(sizeof kTextos / sizeof *kTextos); ++k) m.emplace(kTextos[k][0], k);
        return m;
    }();
    auto it = indice.find(es);
    if (it == indice.end()) {
        if (SDL_getenv("INTERFAZ_GUION")) fprintf(stderr, "SIN TRADUCIR %s\n", es);
        return es;
    }
    return kTextos[it->second][i];
}

std::string rellena(const char* plantilla, std::initializer_list<std::string> valores) {
    std::string s = plantilla;
    size_t p = 0;
    for (auto& v : valores) {
        if ((p = s.find("{}", p)) == std::string::npos) break;
        s.replace(p, 2, v);
        p += v.size();
    }
    return s;
}

// "1 juego", "29 juegos": cada idioma tiene sus plurales (el ruso, tres).
std::string cuantosJuegos(int n) {
    std::string s = std::to_string(n);
    switch (estado::aj.idioma) {
    case 1: return s + (n == 1 ? " game" : " games");
    case 2: return s + (n == 1 ? " jogo" : " jogos");
    case 3: return s + " 款游戏";
    case 4: return s + " 本";
    case 5: { int d = n % 10, c = n % 100;
              return s + (d == 1 && c != 11 ? " игра" : d >= 2 && d <= 4 && (c < 12 || c > 14) ? " игры" : " игр"); }
    default: return s + (n == 1 ? " juego" : " juegos");
    }
}
