// Vice Living's apps for the game's own phone (Vice Living's own phone host, v1.16). One script for the seven apps; APP
// (index.html, from apps.json and the page's ?app=) says which.
// Vice Living writes {game}/mods/ViceLiving/phone/catalog.json; a purchase is a line appended to requests.txt, which Vice Living
// carries out in the game the way its menus do, and answers in results.json.
const $ = (s) => document.querySelector(s);
const money = (n) => '$' + Math.round(Number(n)).toLocaleString('en-US');
const esc = (s) => String(s ?? '').replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
let C = null;           // the catalogue
let catText = '';       // its text as last read: a change of any kind redraws (2026-12-18: only a change of length did,
                        // so a new BuckMe balance with as many digits never showed until the app was opened again)
let busy = false;
let lastErr = '';

// Display-only Chinese mappings for external data file keys (internal routing, hashes and lookups keep original keys).
const REGION_ZH = {
  'Vice City': '罪恶都市', 'Vice Beach': '罪恶海滩', Towns: '城镇',
  'Keys & Islands': '群岛与礁岛', 'Counties & Wilderness': '县郡与荒野',
};
const HOME_KIND_ZH = {
  House: '独栋住宅', Mansion: '豪宅', Trailer: '拖车房', Houseboat: '船屋',
  Motel: '汽车旅馆', Apartment: '公寓', Penthouse: '顶层公寓', Condo: '产权公寓', Cabin: '木屋',
};
const CAR_CAT_ZH = {
  Boats: '船只', 'Coupes & Sedans': '轿跑与轿车', 'Emergency & Military': '应急与军用',
  Helicopters: '直升机', 'Industrial & Utility': '工业与工程', 'Motorcycles & Bicycles': '摩托与自行车',
  Muscle: '肌肉车', 'Off-Road': '越野车', Planes: '飞机', 'Police & Service': '警用与勤务',
  'SUVs & Pickups': 'SUV 与皮卡', 'Special Versions': '特别涂装版', Sports: '跑车',
  'Sports Classics': '经典跑车', Super: '超级跑车', 'Trailers & Trains': '拖车与列车', 'Vans & Buses': '厢式车与巴士',
};
const BIZ_CAT_ZH = {
  'Gas Stations': '加油站', 'Food & Drink': '餐饮酒吧', 'Restaurants & Bars': '餐厅与酒吧',
  Shops: '商铺', 'Hotels & Motels': '酒店与旅馆', 'Entertainment & Leisure': '俱乐部与娱乐场所',
  'Clubs & Venues': '俱乐部与场馆', Services: '服务业',
};
const FURN_CAT_ZH = {
  Appliances: '家用电器', 'Bar & Pantry': '吧台与储藏室', Bathroom: '卫浴', Bedroom: '卧室',
  Chairs: '座椅', Decor: '装饰摆件', Electronics: '电子数码', 'Garage & Shop': '车库与工坊',
  Garden: '庭院花园', 'Gym & Games': '健身与娱乐', Kitchen: '厨房', Lighting: '灯具照明',
  'Music Room': '音乐室', 'Pets & Plants': '宠物与绿植', 'Rugs & Curtains': '地毯与窗帘',
  Sofas: '沙发', Storage: '收纳储物', Tables: '桌台', 'Wall Art': '墙面艺术',
};
const FURN_KIND_ZH = {
  'Arcade & Sports': '街机与运动', Armchairs: '扶手椅', 'Art Studio': '画室用品', 'Bathroom Things': '卫浴用品',
  Beds: '床具', Benches: '长凳', 'Board Games': '桌游', 'Books & Magazines': '书籍与杂志',
  Bottles: '酒瓶与饮料', 'Boxes & Baskets': '收纳盒与篮筐', 'Boxes & Jars': '瓶罐与盒装', Cabinets: '橱柜',
  'Ceiling Lights': '吸顶灯与吊灯', Chairs: '椅子', Clocks: '钟表', 'Coffee Tables': '茶几',
  'Computers & Phones': '电脑与电话', 'Consoles & Sideboards': '玄关柜与餐边柜',
  'Corner & Modular Sofas': '转角与组合沙发', Counters: '吧台与操作台', 'Curtains & Blinds': '窗帘与百叶窗',
  Desks: '书桌与办公桌', 'Dining Tables': '餐桌', 'Door & Bath Mats': '门垫与浴垫', Dressers: '五斗柜',
  'Dressing Tables': '梳妆台', 'Fans & Heating': '风扇与取暖器', 'Floor Lamps': '落地灯', 'For Pets': '宠物用品',
  Fountains: '喷泉', 'Framed Pictures': '装裱画作', 'Fridges & Freezers': '冰箱与冷柜', 'Game Tables': '游戏桌',
  'Garden Ornaments': '庭院装饰', 'Grills & Fire': '烧烤架与火炉', Instruments: '乐器',
  'Kitchen Units & Sinks': '橱柜与水槽', 'Lanterns & Candles': '灯笼与蜡烛', 'Laundry & Cleaning': '洗衣与清洁',
  'Lockers & Filing': '储物柜与文件柜', 'Mattresses & Pillows': '床垫与枕头', Mirrors: '镜子',
  'More Tables': '其他桌台', 'Music & Speakers': '音响与扬声器', 'Neon Signs': '霓虹招牌',
  'Office Chairs': '办公椅', Ornaments: '精致摆件', Paintings: '油画与画作', Party: '派对用品',
  'Patio Chairs': '露台椅', 'Patio Tables': '露台桌', 'Photo Frames': '相框', 'Plates & Glasses': '餐具与杯具',
  Posters: '海报', 'Pots & Pans': '锅具', 'Racks & Stands': '货架与支架', Rugs: '地毯',
  'Salon & Special Seats': '理发椅与特色座椅', Sculptures: '雕塑', Shelves: '搁板与书架',
  'Side Tables': '边桌与床头柜', Signs: '标牌', Sinks: '洗手池', 'Small Appliances': '小家电',
  Sofas: '沙发', Stools: '凳子与吧台凳', 'Stoves & Hoods': '炉灶与油烟机', 'Sun Loungers': '沙滩躺椅',
  'TVs & Projectors': '电视与投影仪', 'Table Lamps': '台灯', Toilets: '马桶', 'Tool Chests': '工具箱',
  Towels: '毛巾', Toys: '玩具', 'Trash Cans': '垃圾桶', 'Trophies & Hunting': '奖杯与狩猎装饰',
  'Tubs & Showers': '浴缸与淋浴', 'Umbrellas & Gazebos': '遮阳伞与凉亭', 'Vases & Plants': '花瓶与绿植',
  'Wall Lamps': '壁灯', Wardrobes: '衣柜', 'Weights & Machines': '哑铃与健身器械', Workbenches: '工作台',
};
const CLOTHES_CAT_ZH = {
  'T-Shirts & Tops': 'T恤与上衣', Shirts: '衬衫', Dresses: '连衣裙', 'Jackets & Coats': '夹克与外套',
  Hoodies: '连帽卫衣', Sweatshirts: '套头卫衣', 'Vests & Gilets': '背心与马甲', 'Sports Tops': '运动上衣',
  Pants: '长裤', Shorts: '短裤', Skirts: '半身裙', Leggings: '紧身裤', Shoes: '鞋靴', Socks: '袜子',
  Swimsuits: '泳装', 'Bras & Bikini Tops': '文胸与比基尼上装', 'Bikini Bottoms & Leggings': '比基尼下装与打底裤',
  'Leggings & Briefs': '打底裤与内裤', 'Unitards & Suits': '连体服与套装', 'Hats & Caps': '帽子',
  Glasses: '眼镜', Watches: '手表', 'Necklaces & Chains': '项链与挂链', 'Earrings & Piercings': '耳饰与穿孔饰品',
  Bracelets: '手链与手镯', Rings: '戒指', Grills: '牙饰', Gloves: '手套',
  'Headphones & Earbuds': '耳机与耳塞', Masks: '面具与口罩', Helmets: '头盔', 'Body Armor': '防弹衣',
};
const PET_CAT_ZH = {
  Dogs: '犬类', Cats: '猫类', Birds: '鸟类', 'Small Pets': '小型宠物', Reptiles: '爬行动物', Farm: '农场动物',
};
const tr = (map, s) => (map && map[s]) || s;

// Files (v1.16): Vice Living's own phone host reads and appends to the files in Vice Living's phone folder itself
// (catalog, results, furniture, clothes, pets, modshop; requests to append to). No phone-kit, no copies, no other way round.
async function readData(name) {
  const t = await phone.call('file.read', name);
  if (t == null) throw new Error(name + '.json 尚未生成');
  return t;
}
async function sendRequest(line) {
  await phone.call('file.append', 'requests', line + '\n');
}

async function load() {
  try {
    catText = await readData('catalog');
    C = JSON.parse(catText);
    lastErr = '';
  } catch (e) {
    C = null;
    lastErr = String(e && (e.message || e));
    phone.log('catalog: ' + lastErr);
  }
  render();
}

// Asks, and goes back a page; while the last request is still under way it stays here and says so (it went back as if it had been done).
function askBack(what, act, id, label) {
  if (busy) return toast('请稍候：上一项操作仍在处理中');
  ask(what, act, id, label);
  history.back();
}
async function ask(what, act, id, label) {
  if (busy) return;
  busy = true;
  const seq = shopSeq = Math.max(Date.now(), shopSeq + 1);  // one count for every request: Vice Living drops a number it has seen
  // A trip (Look Inside, Go Home, Go Outside, Go There) waits in Vice Living until the phone is put away, so the app goes
  // back to the home screen for it without waiting for the answer: file reads can lag on a page with a big photo.
  const trip = (what === 'homes' && (act === 'look' || act === 'enter' || act === 'go')) || ((what === 'biz' || what === 'garages' || what === 'garage') && act === 'go');
  let away = false, gone = false;
  toast(label + '…');
  try {
    await sendRequest(`${seq}|${what}|${act}|${id}`);
    if (trip) { busy = false; phone.close(); return; }
    for (let k = 0; k < 30; k++) {
      await new Promise((r) => setTimeout(r, 200));
      try {
        const r = JSON.parse(await readData('results'));
        if (r.seq === seq) {
          toast(r.text, 5000);
          away = /^(Put the phone away|请先收起手机|请收起手机|收起手机)/.test(r.text);
          gone = act === 'sell' && /^(Selling|正在出售)/.test(r.text);
          break;
        }
      } catch (e) {}
    }
  } catch (e) {
    toast('Vice Living 未响应：请确认 ViceLiving.asi 正在运行（参见 README 故障排查）');
  }
  busy = false;
  // Look Inside / Go There wait until the phone is put away (a teleport with it in your hand leaves it stuck on screen,
  // issue #2): back to the phone's home screen, where B (R) puts it away and the trip starts.
  if (away) { phone.close(); return; }
  // A sale takes the thing off its list: back to the list (2026-12-19). A car's page is its place in the garage list, so
  // staying showed "Gone", or with more cars the next one, its Sell button under the cursor.
  if (gone && location.hash) history.back();
  setTimeout(load, 3000);
  follow(seq);
}
// What came of it ("Bought Primo: it's out on the road") is there a little later than the answer ("Buying Primo")
function follow(seq) {
  let n = 0;
  const t = setInterval(async () => {
    if (shopSeq !== seq || ++n > 30) { clearInterval(t); return; }
    try {
      const r = JSON.parse(await readData('results'));
      if (r.seq !== seq || !r.more || shopSeq !== seq) return;
      clearInterval(t);
      if (r.more !== r.text) toast(r.more, 7000);
      load();
    } catch (e) {}
  }, 500);
}

// Rearrange House starts once the phone is put away: back to the phone's home screen, where B (R) puts it away.
// furniture.json, written once when the game starts: every piece of the shop (v1.21: a file of its own, not in the catalogue)
let FURN = null;
async function loadFurniture() {
  try { FURN = JSON.parse(await readData('furniture')).map((x) => ({ id: x.i, name: x.n, cat: x.c, kind: x.k, design: x.d, price: x.p })); }
  catch (e) { FURN = []; phone.log('furniture: ' + e); }
  render();
}
// The picture on a department's or kind's tile, picked by eye; the others show the middle piece of their list.
const FRONTS = {
  'Sun Loungers': 'prop_am_lounger_bed_01a', 'Salon & Special Seats': 'prop_am_chair_barber_01a', 'Patio Tables': 'prop_am_table_picnic_02a',
  'Tubs & Showers': 'prop_am_bathtub_nm16_apt1b_01a', 'Wall Lamps': 'prop_am_light_sconce_shade_01a', 'Floor Lamps': 'prop_am_light_floor_arc_01a',
  'Ceiling Lights': 'prop_am_light_chandelier_semiflush_01a', 'Curtains & Blinds': 'prop_am_curtain_ky35_hse_01b',
  'Garden Ornaments': 'prop_am_garden_ornament_flamingo_01a', 'Computers & Phones': 'prop_am_laptop_02a', 'Fans & Heating': 'prop_am_fan_stand_01a',
  Sculptures: 'prop_am_statue_lion_01a', Ornaments: 'prop_am_lucky_cat_01a', Party: 'prop_am_balloon_cluster_01a', 'For Pets': 'prop_am_dog_bed_01a',
  'Neon Signs': 'prop_am_sign_neon_fish_01a', 'Racks & Stands': 'mint_garage_shelf_01a', 'Stoves & Hoods': 'prop_am_cooker_01a',
  Tables: 'prop_am_table_15a', Bedroom: 'prop_am_bed_king_02a', Kitchen: 'prop_am_cooker_01a', Bathroom: 'prop_am_bathtub_nm16_apt1b_01a',
  Lighting: 'prop_am_light_floor_arc_01a', 'Wall Art': 'mint_painting_low_02a', Decor: 'prop_am_statue_lion_01a', Electronics: 'prop_am_tv_03b',
  'Gym & Games': 'prop_am_desktop_arcade_01a', 'Pets & Plants': 'prop_am_dog_bed_01a', 'Garage & Shop': 'prop_am_tool_drawer_01e',
  Appliances: 'prop_am_vacuum_01a', Chairs: 'prop_am_chair_wicker_09a',
};
const WALL_OF = new Set(['Framed Pictures', 'Paintings', 'Photo Frames', 'Posters', 'Books & Magazines', 'Neon Signs', 'Rugs', 'Door & Bath Mats']);
async function seeInRoom(id) {
  await ask('homes', 'seefurn', id, '请稍候');
  phone.close();
}
async function tryOn(id) {  // the fitting room: on you, before you pay
  await ask('clothes', 'try', id, '请稍候');
  phone.close();
}
async function startRearrange() {
  await ask('homes', 'rearrange', 'x', '正在启动');
  phone.close();
}

let toastTimer = 0;
function toast(t, ms) {
  const el = $('#toast');
  el.textContent = t;
  el.classList.add('on');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('on'), ms || 3500);
}

// B on an app's first page leaves the app (issue #1). phone-kit's own B goes back in history until the page it saw first,
// but it remembers that page once for every app (sessionStorage is shared), so after switching apps B on the second app's
// first page went back into the first app's page, a dead one: the phone stayed blank until the game was restarted.
window.addEventListener('phone-back', (e) => {
  if ((!location.hash || location.hash === '#') && !document.querySelector('dialog[open]')) { e.preventDefault(); phone.close(); }
});

// ---- views: the hash is the place in the app, so B (history back) goes back a page ----
function go(h) { location.hash = h; }
window.addEventListener('hashchange', render);

function card(o) {
  // o: {href, photo, title, price, line, badge}
  return `<a class="card" href="${o.href}">
    <div class="ph">${o.photo ? `<img loading="lazy" src="${esc(o.photo)}" onerror="this.remove()">` : ''}<span>${esc((o.title || '?')[0])}</span></div>
    <div class="tx"><div class="t">${esc(o.title)}</div>${o.price ? `<div class="p">${esc(o.price)}</div>` : ''}<div class="l">${esc(o.line || '')}</div></div>
    ${o.badge ? `<span class="bd">${esc(o.badge)}</span>` : ''}</a>`;
}
// A tile (v1.21): the picture first, then a name and a line. Two across, or three for things you know by their picture.
function tile(o) {
  return `<a class="tile${o.on ? ' on' : ''}" href="${o.href}"${o.act ? ` onclick="${o.act}"` : ''}><div class="ph">${o.photo ? `<img loading="lazy" src="${esc(o.photo)}" onerror="this.remove()">` : ''}<span>${esc(o.mark || (o.title || '?')[0])}</span></div>` +
    (o.title && !o.bare ? `<div class="t">${esc(o.title)}</div>` : '') + (o.line ? `<div class="l">${o.price ? `<b>${esc(o.price)}</b> ` : ''}${esc(o.line)}</div>` : o.price ? `<div class="l"><b>${esc(o.price)}</b></div>` : '') + '</a>';
}
// A piece's colours, on its page: choosing one shows that piece in this page's place (Back still goes to the list). The one on
// show is marked, and keeps the highlight after a choice; opened from a list, the page starts on its main button.
let picked = '';
const swatches = (list, on, id, label) => tiles(list.map((y) => tile({ href: '#' + id(y), act: `event.preventDefault(); picked = '#${id(y)}'; location.replace(picked)`, photo: APP.photos + (y.i || y.id) + '.jpg', title: label(y), bare: true, on: y === on })), 'swatches');
const tiles = (list, cls = '') => `<div class="tiles ${cls}">${list.join('')}</div>`;
// A list of yours with nothing in it: what comes here, and the way to it
const none = (text, go) => `<div class="empty">${text}</div>` + btn(go || '查看在售列表', 'history.back()');
function row(href, title, right) {
  return `<a class="row" href="${href}"><span class="grow">${esc(title)}</span><span class="r">${esc(right ?? '')}</span><span class="chev">›</span></a>`;
}
function btn(label, onclick, cls = '') {
  return `<button class="sv-button sv-block ${cls}" onclick="${onclick}">${esc(label)}</button>`;
}
// B back to a list puts the highlight on the item you opened from it, not on the list's first item (2026-12-18): the item
// highlighted last on each page is kept, and marked autofocus when the page is drawn again (the SDK focuses that).
const lastFocus = {};
// A button that only changes a setting draws the page again: the highlight stays on it (2026-12-23). For this visit to the
// page only, so opening a page again never starts on its Sell button.
let lastBtn = null;
// Some buttons turn into their opposite once pressed (Hire a manager / Let the manager go) or give way to their neighbour
// (Set prices high / Set prices normal): the highlight goes to that one, not to the top of the page (v1.21).
const TURNS = { hire: 'fire', fire: 'hire', rent: 'unrent', unrent: 'rent', party: 'partyend', partyend: 'party', livein: 'liveout', liveout: 'livein', along: 'home', home: 'along', restock: 'cancelrun',
  cancelrun: 'restock', hpusual: 'hpup', svusual: 'svup', price0: 'price\\d', price1: 'price\\d', price2: 'price\\d', ask0: 'ask\\d', ask1: 'ask\\d', ask2: 'ask\\d' };
function sameButton(act) {
  const all = [...document.querySelectorAll('#app button[onclick]')], same = all.find((e) => e.getAttribute('onclick') === act);
  const m = same ? null : /ask\('(\w+)','(\w+)'/.exec(act || '');
  if (!m || !TURNS[m[2]]) return same || null;
  const re = new RegExp(`ask\\('${m[1]}','${TURNS[m[2]]}'`);
  return all.find((e) => re.test(e.getAttribute('onclick'))) || null;
}
phone.on('focus', (el) => {
  const get = (a) => el && el.getAttribute && el.getAttribute(a);
  const h = get('href');
  if (h) lastFocus[location.hash] = h;
  lastBtn = !h && get('onclick') ? { hash: location.hash, act: get('onclick') } : null;
});
function page(title, body, sub) {
  const press = lastBtn && lastBtn.hash === location.hash ? lastBtn.act : '';
  $('#app').innerHTML = `<header class="hd"><h1>${esc(title)}</h1>${sub ? `<div class="sub">${esc(sub)}</div>` : ''}</header>${body}`;
  const want = lastFocus[location.hash];
  const same = press ? sameButton(press) : null;
  const back = same || !want ? same : [...document.querySelectorAll('#app [href]')].find((e) => e.getAttribute('href') === want);
  const sw = picked === location.hash ? $('#app .swatches .on') : !back && $('#app .swatches') ? $('#app .sv-button') : null;
  picked = '';
  const at = sw || back;
  if (at) at.setAttribute('autofocus', '');
  const first = at || $('#app a, #app button');
  if (first) first.focus({ preventScroll: true });
  window.scrollTo(0, 0);
  if (at) at.scrollIntoView({ block: at === back ? 'center' : 'nearest' });
}
function bank() {
  if (!C || !(C.bank >= 0)) return '';
  return (C.cash >= 0 ? '现金 ' + money(C.cash) + ' \u00b7 ' : '') + 'BuckMe ' + money(C.bank) + (C.leonida >= 0 ? ' \u00b7 银行 ' + money(C.leonida) : '') +  // Leonida Account, when it's in
    (C.savings > 0 ? ' \u00b7 储蓄 ' + money(C.savings) : '');
}
function groups(list, key) {
  const m = new Map();
  for (const x of list) { const k = x[key] || '其他'; if (!m.has(k)) m.set(k, []); m.get(k).push(x); }
  return m;
}
// ---- the economy (v1.19): what an area's prices do, loans, the books ----
const eco = () => C.eco || { mode: 0, loans: [], books: [], market: {}, overdue: 0 };
const signed = (n) => (n < 0 ? '-' : '+') + money(Math.abs(n));
const days = (n) => `${n} 天`;
function market(area) {  // "Prices here: 8% above usual, up 2% this week"
  const m = (eco().market || {})[area];
  if (!m) return '';
  const off = m[0] - 100, wk = m[1];
  return `<div class="line">${esc(area)}行情：${off === 0 ? '价格正常' : `比平时${off > 0 ? '高' : '低'} ${Math.abs(off)}%`}` +
    `${wk ? `，近一周${wk > 0 ? '上涨' : '下跌'} ${Math.abs(wk)}%` : ''}</div>`;
}
function loanBtn(kind, act, x, id) {  // a fifth now, the rest a day at a time
  if (!x.down || (eco().loans || []).length >= 3) return '';
  return btn(`贷款购买 · 首付 ${money(x.down)} · 每日 ${money(x.daily)}`, `confirm2(this, () => ask('${kind}','${act}',${id},'正在办理贷款'), '再次点击确认贷款')`, 'sv-outline');
}
function owesLine(kind, x) {
  const l = (eco().loans || []).find((y) => y.kind === kind && y.id === x.id);
  return l ? `<a class="line" href="#books/loans">贷款：剩余 ${money(l.left)} · 每日 ${money(l.daily)} ›</a>` : '';
}
function booksRow() {
  const e = eco(), last = (e.books || [])[e.books.length - 1];
  return row('#books', '账本与贷款', e.overdue > 0 ? '逾期 ' + money(e.overdue) : last ? '昨夜 ' + signed(net(last)) : '');
}
const net = (b) => b[1] - b[2] + b[3] - b[4] - b[5] - b[6];  // [day, takings, costs, rent, bills, loans, fees]
// Books and Loans: a short menu, one page for each part (one long page was mostly text with its buttons at the end).
function booksView(h) {
  const e = eco(), books = [...(e.books || [])].reverse(), loans = e.loans || [];
  const areas = Object.entries(e.market || {}).sort((x, y) => y[1][1] - x[1][1] || y[1][0] - x[1][0]);
  const MODES = [['休闲', '固定价格，无账单、无运营成本。'], ['标准', '价格随市场波动，房产有账单，商业有运营成本。'],
    ['困难', '收入更低，成本与账单更高。']];
  const pct = (v) => `${v[0]}%${v[1] ? ` ${v[1] > 0 ? '▲' : '▼'} ${Math.abs(v[1])}%` : ''}`;
  let b = '';
  if (h[1] === 'nights') {
    if (!books.length) return page('昨夜收支', '<div class="empty">暂无记录。拥有房产或商业后，账本会在每晚午夜结算。</div>');
    const t = books[0], part = [['商业营收', t[1]], ['运营成本', -t[2]], ['租客租金', t[3]], ['房产账单', -t[4]], ['贷款还款', -t[5]], ['维修与意外开销', -t[6]]];
    b += `<div class="price${net(t) < 0 ? ' owed' : ''}">${signed(net(t))}</div>` + part.filter((p) => p[1]).map((p) => `<div class="line sum"><span>${p[0]}</span><b>${signed(p[1])}</b></div>`).join('');
    const week = books.slice(0, 7);  // how the last nights add up
    if (week.length > 1) b += `<div class="line sum"><span>近 ${days(week.length)} 合计</span><b>${signed(week.reduce((n, d) => n + net(d), 0))}</b></div>`;
    if (books.length > 1) b += '<div class="sec">历史账单</div>' + books.slice(1, 8).map((d, i) => `<div class="line sum"><span>${i ? days(i + 1) + '前' : '前天夜间'}</span><b>${signed(net(d))}</b></div>`).join('');
    return page('昨夜收支', b);
  }
  if (h[1] === 'savings') return page('储蓄', `<div class="price">${money(C.savings || 0)}</div>` +
    `<div class="note">BuckMe 存不下的资金会暂存于此，购买房产和商业时也可直接使用。</div>` +
    (C.savings > 0 ? btn('转入账户', `ask('eco','withdraw','','正在转账')`) : ''), bank());
  if (h[1] === 'loans') {
    const arg = (l, more) => JSON.stringify(l.kind + '/' + l.id + (more ? '/' + more : '')).replace(/"/g, '&quot;');
    // Paying extra keeps the days and lowers each day's payment.
    const extra = (l) => [10000, 50000, 250000].filter((n) => n < l.left).slice(-2).map((n) =>
      btn('提前还款 \u00b7 ' + money(n), `confirm2(this, () => ask('eco','payextra',${arg(l, n)},'正在还款'), '再次点击确认还款')`, 'sv-outline')).join('');
    b += loans.map((l) => `<div class="sec">${esc(l.name)}</div><div class="line">剩余 ${money(l.left)} · 每日 ${money(l.daily)} · 还剩 ${days(l.days)}</div>` +
      btn('一次还清 · ' + money(l.left), `confirm2(this, () => ask('eco','payoff',${arg(l)},'正在还清'), '再次点击确认还款')`, 'sv-outline') + extra(l)).join('');
    b += `<div class="note">${!e.canLoan ? '新贷款已在 economy.ini 中关闭。' : loans.length >= 3 ? '最多同时持有 3 笔贷款。' :
      '购买房产和商业可支付 20% 首付贷款：在对应详情页选择“贷款购买”。最多同时持有 3 笔贷款。'}</div>`;
    return page('贷款', b, bank());
  }
  const re = APP.id === 'realestate', forSale = ((re ? C.homes : C.biz) || []).filter((x) => !x.owned);
  if (h[1] === 'prices') {  // only the areas with something to buy, with how many
    const n = {};
    for (const x of forSale) n[x.area] = (n[x.area] || 0) + 1;
    return page('各区行情', '<div class="note">100% 为常规价格，箭头表示近一周涨跌幅。</div>' +
      areas.filter(([k]) => n[k]).map(([k, v]) => row('#books/area/' + encodeURIComponent(k), `${k} (${n[k]})`, pct(v))).join(''));
  }
  if (h[1] === 'area') {
    const area = h.slice(2).join('/'), list = forSale.filter((x) => x.area === area);
    return page(area, market(area) + (list.map(re ? homeCard : bizCard).join('') || `<div class="empty">该区域暂无在售${re ? '房产' : '商业'}。</div>`));
  }
  if (h[1] === 'mode') return page('经济模式', `<div class="price">${MODES[e.mode][0]}</div><div class="line">${MODES[e.mode][1]}</div><div class="sec">切换模式</div>` +
    [0, 1, 2].filter((k) => k !== e.mode).map((k) => `<div class="note">${MODES[k][1]}</div>` +
      btn('切换为' + MODES[k][0] + '模式', `confirm2(this, () => ask('eco','mode${k}','','正在切换经济模式'), '再次点击确认切换')`, 'sv-outline')).join(''));
  // What homes cost and sell for (v1.21): ten at a time, or back to the usual.
  if (h[1] === 'homeprices') {
    const set = (name, v, usual, lo, hi, k, text) => `<div class="sec">${name}</div><div class="price">${v}%</div><div class="line">${text}</div>` +
      (v < hi ? btn('提高 10%', `ask('eco','${k}up','','正在设置')`, 'sv-outline') : '') + (v > lo ? btn('降低 10%', `ask('eco','${k}down','','正在设置')`, 'sv-outline') : '') +
      (v !== usual ? btn(`恢复默认 ${usual}%`, `ask('eco','${k}usual','','正在设置')`, 'sv-outline') : '');
    return page('房价设置', set('购房价格', e.homePrices, 100, 10, 500, 'hp', '相对于常规价格的比例，仅影响今后购买的房产，已拥有房产保持原购入价。') +
      set('出售回收比例', e.homeSale, 80, 0, 100, 'sv', '出售房产时按当前市场价返还的比例。'));
  }
  if (e.overdue > 0) b += `<div class="price owed">逾期 ${money(e.overdue)}</div><div class="note">一周内每日增长 5%，并会自动从次日收入中扣除。</div>` +
    btn('立即缴纳 · ' + money(e.overdue), `confirm2(this, () => ask('eco','paybills','','正在缴纳'), '再次点击确认付款')`);
  b += row('#books/nights', '昨夜收支', books.length ? signed(net(books[0])) : '暂无记录') +
    row('#books/loans', '贷款', loans.length ? '剩余 ' + money(loans.reduce((n, l) => n + l.left, 0)) : '无');
  if (C.savings > 0) b += row('#books/savings', '储蓄', money(C.savings));
  if (areas.length) b += row('#books/prices', '各区行情', '');
  if (APP.id === 'realestate' && e.homePrices) b += row('#books/homeprices', '房价设置', e.homePrices + '%');
  b += row('#books/mode', '经济模式', MODES[e.mode][0]);
  return page('账本与贷款', b, bank());
}
function hero(photo, title, plain) {
  const other = plain && plain !== photo ? `if (!this.dataset.p) { this.dataset.p = 1; this.src = '${esc(plain)}'; } else this.remove()` : 'this.remove()';
  return `<div class="hero">${photo ? `<img src="${esc(photo)}" onerror="${other}">` : ''}<span>${esc((title || '?')[0])}</span></div>`;
}

function render() {
  if (!C) {
    page(APP.title, '<div class="empty">正在等待 Vice Living 响应…<br><br>游戏启动数秒后，Vice Living 会自动生成此应用的数据列表。' +
      '<br><br>如果一直停留在此界面，说明 ViceLiving.asi 未正常运行，请查看 Vice Living 的 README 故障排查说明。<br><br><small>' + esc(lastErr) + '</small></div>');
    return;
  }
  const h = decodeURIComponent(location.hash.slice(1)).split('/');
  VIEWS[APP.id](h);
}

// ---- Mod Shop (v1.16): the Cars app's pages for one vehicle of yours. Vice Living writes modshop.json when it opens; a
// highlighted part goes on the vehicle to see ("try"; on foot you're turned to face it), Enter twice buys it, leaving the kind's page takes off what wasn't
// bought ("untry"), leaving the shop closes it (the camera goes back). The phone put away closes it in the game too.
let SHOP = null, shopSeq = 0, tryTimer = 0;
let shopAt = '';  // the part row highlighted on a kind's page: kept through any redraw (a bank refresh, a purchase)
let shopNoTry = '';  // after Take It Off the highlight lands on the first part: that landing doesn't put it on
const KIND_WORDS = ['', '船只', '直升机', '飞机'];
function shopSay(act, id) {  // no answer waited for
  shopSeq = Math.max(Date.now(), shopSeq + 1);
  sendRequest(`${shopSeq}|shop|${act}|${id ?? 'x'}`).catch(() => {});
}
async function loadShop() {
  try { SHOP = JSON.parse(await readData('modshop')); } catch (e) { SHOP = null; }
}
async function waitAnswer(seq) {
  for (let k = 0; k < 30; k++) {
    await new Promise((r) => setTimeout(r, 200));
    try { const r = JSON.parse(await readData('results')); if (r.seq === seq) return r.text; } catch (e) {}
  }
  return '';
}
async function openShop(id) {
  if (busy) return;
  busy = true;
  toast('正在打开改装店…');
  const seq = shopSeq = Math.max(Date.now(), shopSeq + 1);
  let text = '';
  try { await sendRequest(`${seq}|shop|open|${id}`); text = await waitAnswer(seq); } catch (e) {}
  busy = false;
  if (!/^(Mod Shop|改装店)/.test(text)) { toast(text || 'Vice Living 未响应：请确认 ViceLiving.asi 已正确安装并运行'); return; }
  await loadShop();
  if (!SHOP || SHOP.car !== id) { toast('未获取到改装店零件列表，请重试'); return; }
  go('#shop');
}
// Bought or taken off: the list again once Vice Living has written it (its seq goes up), the highlight where it was.
// Redrawn when the shop's answer is in; the highlight stays on the part (by id: document.activeElement is not always the
// row the d-pad is on), else the row it was on.
async function shopRefresh(was, part) {
  for (let k = 0; k < 40; k++) {
    await new Promise((r) => setTimeout(r, 250));
    let s = null;
    try { s = JSON.parse(await readData('modshop')); } catch (e) {}
    if (s && s.seq !== was) {
      SHOP = s;
      const a = document.activeElement, at = a ? [...document.querySelectorAll('#app a, #app button')].indexOf(a) : -1, y = window.scrollY;
      render();
      const e = (part && document.querySelector(`#app [data-part="${part}"]`)) || (at >= 0 ? [...document.querySelectorAll('#app a, #app button')][at] : null);
      if (e) { document.querySelectorAll('#app [autofocus]').forEach((x) => x.removeAttribute('autofocus')); e.setAttribute('autofocus', 'keep'); }
      window.scrollTo(0, y);
      return;
    }
  }
}
function shopBuy(el, id) {
  const k = SHOP && SHOP.kinds[Number(el.dataset.kind)];
  if (!k) return;
  const p = k.parts.find((x) => x[0] === id);
  if (p && p[2]) { toast('当前已安装此部件'); return; }
  confirm2(el, () => { const was = SHOP.seq; ask('shop', 'buy', id, '正在购买').then(() => shopRefresh(was, id)); }, '再次点击确认购买 · ' + money(k.price));
}
function shopOff(el, i) {
  confirm2(el, () => { const was = SHOP.seq; ask('shop', 'off', String(i), '正在拆卸').then(() => { shopNoTry = (SHOP.kinds[i].parts[0] || [])[0] || ''; shopAt = shopNoTry; shopRefresh(was, shopNoTry); }); }, '再次点击确认拆卸');
}
// A part highlighted a moment goes on the vehicle (not on every row scrolled past).
phone.on('focus', (el) => {
  const id = el && el.dataset && el.dataset.part;
  clearTimeout(tryTimer);
  if (location.hash.startsWith('#shopk/')) shopAt = id || '';
  if (id && id === shopNoTry) { shopNoTry = ''; return; }
  shopNoTry = '';
  if (id && SHOP) tryTimer = setTimeout(() => shopSay('try', id), 180);
});
function shopView(h) {
  if (!SHOP) return page('改装店', '<div class="empty">请先在“我的车库”中打开车辆详情页，再进入改装店。</div>');
  const kinds = SHOP.kinds || [];
  if (h[0] === 'shopk') {
    const i = Number(h[1]), k = kinds[i];
    if (!k) return page('已失效', '<div class="empty">该车辆不支持此改装项。</div>');
    let b = `<div class="line">${esc(k.g)} · 每件 ${money(k.price)}</div>`;
    if (k.on && k.off) b += btn('拆卸此部件 · 免费', `shopOff(this, ${i})`, 'sv-outline');
    b += k.parts.map((p) => `<button class="row part" data-part="${p[0]}" data-kind="${i}"${p[0] === shopAt ? ' autofocus' : ''} onclick="shopBuy(this, '${p[0]}')"><span class="grow">${esc(p[1])}</span><span class="r">${p[2] ? '已装' : ''}</span></button>`).join('');
    b += '<div class="note">选中任意部件即可实时预览效果，连续按两次即可购买；返回上一页将自动卸下未购买的预览部件。</div>';
    return page(k.k, b, SHOP.name + ' · ' + bank());
  }
  if (h[0] === 'shopg') {
    const list = kinds.map((k, i) => [k, i]).filter(([k]) => k.g === h[1]);
    return page(h[1], list.map(([k, i]) => row('#shopk/' + i, k.k, k.on || '')).join(''), SHOP.name);
  }
  const grp = groups(kinds, 'g');
  page('改装店', [...grp].map(([g, v]) => row('#shopg/' + encodeURIComponent(g), g, v.length)).join('') +
    '<div class="note">站在车辆旁几步处可清晰查看改装效果（坐在车内则从驾驶视角查看）。价格按车价计算，购买后的部件会永久保留。</div>', SHOP.name + ' · ' + bank());
}
// Into a kind's page: the vehicle as bought. Out of it: what wasn't bought comes off. Out of the
// shop: it closes.
let lastHash = location.hash;
window.addEventListener('hashchange', () => {
  const was = decodeURIComponent(lastHash.slice(1)).split('/'), now = decodeURIComponent(location.hash.slice(1)).split('/');
  lastHash = location.hash;
  if (APP.id !== 'cars') return;
  const inShop = (x) => x[0] === 'shop' || x[0] === 'shopg' || x[0] === 'shopk';
  clearTimeout(tryTimer);
  if (now[0] === 'shopk' && !(was[0] === 'shopk' && was[1] === now[1])) { shopAt = ''; shopSay('kind', now[1]); }
  else if (was[0] === 'shopk' && inShop(now)) shopSay('untry');
  else if (inShop(was) && !inShop(now)) shopSay('close');
});

// ---- Real Estate ----
const attrId = (id) => JSON.stringify(id).replace(/"/g, '&quot;');
// Homes you can go to at once: yours, not rented out, not the one you're in (v1.21, Go Home on the first page)
const goHomes = (homes) => homes.filter((x) => x.owned && !x.rented && x.name !== C.inHome);
function homeCard(x) {
  return card({ href: '#home/' + x.id, photo: APP.photos + x.id + '.jpg', title: x.name,
    price: x.owned ? (x.rented ? '已拥有 · 出租中，' + money(x.rent) + '/天' : '已拥有') : money(x.price), line: `${tr(HOME_KIND_ZH, x.kind)}，${x.rooms} 间房，${x.m2} m² · ${x.area}` });
}
function bizCard(x) {
  return card({ href: '#place/' + x.id, photo: APP.photos + x.id + '.jpg', title: x.name,
    price: x.owned ? '已拥有 · ' + money(x.income) + '/天' + (x.shift ? ' · 配送中' : x.run ? ' · 补货中' : x.boost ? ' · 已补货' : '') : money(x.price), line: `${tr(BIZ_CAT_ZH, x.cat)} · ${x.area}` });
}
function garageCard(x) {
  return card({ href: '#gar/' + x.id, photo: APP.photos + x.id + '.jpg', title: x.name,
    price: x.owned ? `已拥有 · 已停 ${x.cars.length}/${x.spaces} 辆` : x.home ? '随房产附带' : money(x.price), line: `车库，${x.spaces} 车位 · ${x.area}` });
}
// Garages (2026-12-17): the house garages nothing in the game uses. Bought here; used at their door (E / D-pad right).
function garagesView(h) {
  const all = C.garages || [];
  if (h[0] === 'gar') {
    const x = all.find((y) => y.id === h[1]);
    if (!x) return page('已失效', '<div class="empty">该车库已不在列表中。</div>');
    const id = JSON.stringify(x.id).replace(/"/g, '&quot;');
    let b = hero(APP.photos + x.id + '.jpg', x.name) +
      `<div class="facts"><div><b>${x.spaces}</b> 车位</div><div><b>独立车库</b></div></div>
       <div class="line">${esc(x.area)}，${esc(tr(REGION_ZH, x.region))}</div>`;
    if (x.owned) {
      b += `<div class="price">已拥有 · 已用 ${x.cars.length}/${x.spaces} 车位</div>` +
        (x.cars.length ? '<div class="sec">车库内车辆</div>' + x.cars.map((c) => `<div class="line">${esc(c)}</div>`).join('') : '') +
        btn('前往此处', `ask('garages','go',${id},'正在前往')`) +
        (x.home ? `<div class="note">此车库隶属于 ${esc(x.with)}：出售该房产时会一并出售，停放其中的车辆将退回你的车辆列表。</div>`
        : x.cars.length ? '<div class="note">出售车库前请先将停放的车辆全部取出。</div>'
          : btn('出售 · ' + money(x.sells), `confirm2(this, () => ask('garages','sell',${id},'正在出售'))`, 'sv-destructive')) +
        '<div class="note">驾车开至车库门前按 E / 十字键右即可入库。步行在门前按 E 取出车辆，长按 E 切换下一辆。</div>';
    } else if (x.home) {
      b += `<div class="price">随 ${esc(x.with)} 附带</div>` +
        btn('查看所属房产', `location.hash = '#home/' + ${JSON.stringify(x.home).replace(/"/g, '&quot;')}`) +
        btn('前往此处', `ask('garages','go',${id},'正在前往')`, 'sv-outline') +
        '<div class="note">建在该房产地块上：购入对应房产后自动归你所有。</div>';
    } else {
      b += `<div class="price">${money(x.price)}</div>` +
        btn('购买 · ' + money(x.price), `confirm2(this, () => ask('garages','buy',${id},'正在购买'), '再次点击确认购买')`) +
        btn('前往此处', `ask('garages','go',${id},'正在前往')`, 'sv-outline') +
        btn(x.map ? '从地图取消标记' : '在地图上标记', `ask('garages','map',${id},'正在标记')`, 'sv-outline') +
        '<div class="note">停入车库的车辆会完整保存涂装与改装件并收离大世界，随时可取出驾驶。</div>';
    }
    return page(x.name, b, bank());
  }
  if (h[0] === 'mygar') return page('我的车库', all.filter((x) => x.owned).map(garageCard).join('') || none('车库可安全存放你的爱车。你已购买的车库会显示在这里。'), bank());
  if (h[0] === 'garea') {
    const list = all.filter((x) => !x.owned && !x.home && (h[1] === '*' || x.region === h[1])).sort((a, b) => a.price - b.price);
    return page(h[1] === '*' ? '全部车库' : tr(REGION_ZH, h[1]), list.map(garageCard).join(''), `共 ${list.length} 处在售，按价格从低到高`);
  }
  const mine = all.filter((x) => x.owned).length, sale = all.filter((x) => !x.owned && !x.home);
  const reg = groups(sale, 'region');
  page('车库', row('#mygar', '我的车库', mine) + row('#garea/*', '全部车库', sale.length) +
    '<div class="sec">按地区浏览</div>' + [...reg].map(([k, v]) => row('#garea/' + encodeURIComponent(k), tr(REGION_ZH, k), v.length)).join(''), bank());
}
// Motels (v1.21): rooms by the night or the week. Checked in at the room's own door; here to find one, stay on or leave early.
function motelCard(x) {
  return card({ href: '#motel/' + x.id, photo: APP.photos + x.id + '.jpg', title: x.name, price: x.till ? '已入住 · ' + x.till : money(x.night) + ' / 晚', line: `汽车旅馆客房，${x.m2} m² · ${x.area}` });
}
function motelsView(h) {
  const all = [...(C.motels || [])].sort((a, b) => !!b.till - !!a.till || a.night - b.night);
  if (h[0] !== 'motel') return page('汽车旅馆', all.map(motelCard).join('') || '<div class="empty">暂无汽车旅馆客房。</div>', bank());
  const x = all.find((y) => y.id === h[1]);
  if (!x) return page('已失效', '<div class="empty">该客房已不在列表中。</div>');
  const id = JSON.stringify(x.id).replace(/"/g, '&quot;');
  let b = hero(APP.photos + x.id + '.jpg', x.name) + `<div class="line">${esc(x.area)}，${esc(tr(REGION_ZH, x.region))}</div>`;
  if (x.till) b += `<div class="price">已入住 · ${esc(x.till)}</div>` + btn('前往此处', `ask('homes','go',${id},'正在前往')`) +
    btn('续住一晚 · ' + money(x.night), `confirm2(this, () => ask('homes','more',${id},'正在向前台付款'), '再次点击确认付款')`, 'sv-outline') +
    btn('提前退房', `confirm2(this, () => ask('homes','checkout',${id},'正在退房'), '再次点击确认：退房不退款')`, 'sv-destructive');
  else b += `<div class="price">${money(x.night)} / 晚</div><div class="line">${money(x.week)} / 周</div>` +
    '<div class="note">请前往客房门前办理入住，退房时间为 11:00。</div>' + btn('前往此处', `ask('homes','go',${id},'正在前往')`);
  return page(x.name, b + btn(x.map ? '从地图取消标记' : '在地图上标记', `ask('homes','map',${id},'正在标记')`, 'sv-outline'), bank());
}
const VIEWS = {
  realestate(h) {
    const homes = C.homes || [];
    if (h[0] === 'motel' || h[0] === 'motels') return motelsView(h);
    if (['garages', 'gar', 'mygar', 'garea'].includes(h[0])) return garagesView(h);
    if (h[0] === 'books') return booksView(h);
    if (h[0] === 'home') {
      const x = homes.find((y) => y.id === h[1]);
      if (!x) return page('已失效', '<div class="empty">该房产已不在列表中。</div>');
      const id = JSON.stringify(x.id).replace(/"/g, '&quot;');
      let b = hero(APP.photos + x.id + '.jpg', x.name) +
        `<div class="facts"><div><b>${x.rooms}</b> 间房</div><div><b>${x.m2}</b> m²</div><div><b>${esc(tr(HOME_KIND_ZH, x.kind))}</b></div></div>
         <div class="line">${esc(x.area)}，${esc(tr(REGION_ZH, x.region))}</div>`;
      const gar = (C.garages || []).filter((g) => g.home === x.id);
      if (gar.length) b += gar.map((g) => `<a class="line" href="#gar/${encodeURIComponent(g.id)}">附带 ${g.spaces} 车位车库${g.owned && g.cars.length ? ` · 已停 ${g.cars.length} 辆` : ''} ›</a>`).join('');
      if (x.owned) {
        b += `<div class="price">已拥有${x.repair < 100 ? ` · 修复进度 ${x.repair}%` : ''}${x.rented ? ' · 出租中' : ''}</div>` + market(x.area) + owesLine('home', x) +
          (eco().mode && !x.story && x.repair >= 100 ? `<div class="line">${x.extra ? `已添置家具：每日租金额外 +${money(x.extra)}` : '添置家具可提高每日租金'}</div>` : '');
        if (x.gas) b += '<div class="note"><b>室内充满毒气：</b>这里是游戏剧情中的熏蒸毒气屋，误开放了购买。出售后将全额退还购房价款。</div>';
        if (x.rented) {  // renting out (v1.13): tenants live there, so no going in
          b += (x.empty ? `<div class="note">空置中：已 ${days(x.empty)} 无人承租，调低租金可更快找到租客。</div>`
                        : `<div class="note">租客每个游戏日午夜支付 ${money(x.rent)} 租金。</div>`) +
            btn('前往门外', `ask('homes','go',${id},'正在前往门外')`) +
            (x.asks ? [0, 1, 2].filter((k) => k !== x.ask).map((k) => btn(`设为${['低', '标准', '高'][k]}租金 · 每日 ${money(x.asks[k])}${[' · 租客租期最长', '', ' · 租客退租更快'][k]}`, `ask('homes','ask${k}',${id},'正在调整租金')`, 'sv-outline')).join('') : '') +
            btn('停止出租', `confirm2(this, () => ask('homes','unrent',${id},'正在请租客搬离'), '再次点击确认：租客将搬出')`, 'sv-outline');
        } else {
          if (x.bills) b += `<div class="line">每日账单：${money(x.bills)}</div>`;
          b += (C.inHome === x.name ? '' : btn('回家', `ask('homes','enter',${id},'正在回家')`)) + btn('前往门外', `ask('homes','go',${id},'正在前往门外')`, C.inHome === x.name ? '' : 'sv-outline');
          if (!x.story && x.repair >= 100) b += C.partyAt === x.id ? btn('送客散场', `ask('homes','partyend',${id},'正在结束派对')`, 'sv-outline')
            : C.partyEnding === x.id ? '<div class="note">大家正在陆续离开</div>'
            : btn('举办派对 · $250', `confirm2(this, () => ask('homes','party',${id},'正在邀请好友'), '再次点击确认付款')`, 'sv-outline');
          if (!x.story && x.repair >= 100) b += C.liveAt === x.id
            ? `<div class="line">${esc(C.liveName)}住在这里${C.liveNow ? ` · ${esc(C.liveNow)}` : ''}</div>` +
              btn('在家碰面', `ask('homes','meetup',${id},'正在联系对方')`, 'sv-outline') +
              btn(`请${esc(C.liveName)}搬出`, `confirm2(this, () => ask('homes','liveout',${id},'正在收拾行李'), '再次点击确认：对方将搬出')`, 'sv-outline')
            : btn(`邀请${esc(C.liveName || '搭档')}同住`, `ask('homes','livein',${id},'正在发出邀请')`, 'sv-outline');
          if (!x.story) b += btn('对外出租 · 每日 ' + money(x.rent), `confirm2(this, () => ask('homes','rent',${id},'正在寻找租客'), '再次点击确认：出租期间无法入内')`, 'sv-outline');
        }
        b += btn('出售 · ' + money(x.sells || 0), `confirm2(this, () => ask('homes','sell',${id},'正在出售'))`, 'sv-destructive');
      } else {
        b += `<div class="price">${money(x.price)}</div>` + market(x.area) + (x.bills ? `<div class="line">每日账单：${money(x.bills)} · 参考日租 ${money(x.rent)}</div>` : '') +
          btn('购买 · ' + money(x.price), `confirm2(this, () => ask('homes','buy',${id},'正在购买'), '再次点击确认购买')`) +
          loanBtn('homes', 'loan', x, id) +
          (x.fixer ? btn('按毛坯房购买 · ' + money(x.fixer), `confirm2(this, () => ask('homes','fixer',${id},'正在购买'), '再次点击确认购买')`, 'sv-outline') : '') +
          btn('进屋看房', `ask('homes','look',${id},'正在进屋看房')`, 'sv-outline') +
          btn('前往此处', `ask('homes','go',${id},'正在前往')`, 'sv-outline') +
          btn(x.map ? '从地图取消标记' : '在地图上标记', `ask('homes','map',${id},'正在标记')`, 'sv-outline');
      }
      return page(x.name, b, bank());
    }
    if (h[0] === 'warp') return page('快捷回家', goHomes(homes).map((x) => btn(x.name, `ask('homes','enter',${attrId(x.id)},'正在回家')`, 'sv-outline')).join('') +
      '<div class="note">收起手机后即可立刻传送回家。</div>', '');
    if (h[0] === 'mine') return page('我的房产', homes.filter((x) => x.owned).map(homeCard).join('') || none('购买的房产会显示在这里：可进入、翻修、添置家具、出租或出售。'), bank());
    if (h[0] === 'area') {
      const list = homes.filter((x) => !x.owned && (h[1] === '*' || x.region === h[1])).sort((a, b) => a.price - b.price);
      return page(h[1] === '*' ? '全部房源' : tr(REGION_ZH, h[1]), list.map(homeCard).join(''), `共 ${list.length} 套在售，按价格从低到高`);
    }
    const mine = homes.filter((x) => x.owned).length;
    const reg = groups(homes.filter((x) => !x.owned), 'region');
    const go = goHomes(homes);
    let b = row('#mine', '我的房产', mine) + (go.length > 1 ? row('#warp', '快捷回家', go.length) : go.length ? btn('快捷回家', `ask('homes','enter',${attrId(go[0].id)},'正在回家')`, 'sv-outline') : '') +
      row('#area/*', '全部房源', homes.length - mine) +
      row('#garages', '车库', (C.garages || []).filter((g) => !g.owned && !g.home).length) +
      ((C.motels || []).length ? row('#motels', '汽车旅馆', C.motels.some((x) => x.till) ? '入住中' : C.motels.length) : '') + booksRow() +
      '<div class="note">车辆、家具、商业、室内布置、精品店和宠物均有独立应用。主屏幕没看到？在最后一行继续按“下”键，或打开“下一页”。</div>';
    b += '<div class="sec">按地区浏览</div>' + [...reg].map(([k, v]) => row('#area/' + encodeURIComponent(k), tr(REGION_ZH, k), v.length)).join('');
    b += btn(C.saleMap ? '取消地图在售房源标记' : '在地图上标记全部在售房源', `ask('homes','salemap','','正在标记')`, 'sv-outline') +
      btn(C.fixers ? '关闭毛坯房房源' : '同时提供毛坯房房源', `ask('homes','fixers','','正在更新房源列表')`, 'sv-outline') +
      btn(C.needs ? '关闭生活需求系统' : '开启生活需求系统', `ask('homes','needs','','正在切换')`, 'sv-outline') +
      (C.needs ? `<div class="note">饱食、睡眠、卫生与娱乐会随时间下降。回家可恢复各项状态，状态极佳时打工班次收入额外 +10%。${C.feel ? ' ' + esc(C.feel) + '。' : ''}</div>` : '');
    page('房产', b, bank());
  },

  // ---- Cars ----
  cars(h) {
    const dealer = C.dealer || [], mine = C.cars || [];
    const photo = (key) => APP.photos + key + '.jpg';
    if (h[0] === 'shop' || h[0] === 'shopg' || h[0] === 'shopk') return shopView(h);
    if (h[0] === 'car') {
      const x = dealer.find((y) => y.id === h[1]);
      if (!x) return page('已下架', '<div class="empty">该车型已停止销售。</div>');
      const deliverNote = {
        Boats: '将配送至附近开阔水域（若附近无水域则停放于码头），并保留全部涂装与改装件。',
        船只: '将配送至附近开阔水域（若附近无水域则停放于码头），并保留全部涂装与改装件。',
        Helicopters: '将配送至附近开阔空地（若附近无合适空地则停放于机场停机坪）。',
        直升机: '将配送至附近开阔空地（若附近无合适空地则停放于机场停机坪）。',
        Planes: '将配送至附近可滑行起飞的平坦空地（若附近无合适场地则停放于机场）。',
        飞机: '将配送至附近可滑行起飞的平坦空地（若附近无合适场地则停放于机场）。',
      }[x.cat] || '将直接配送到你身旁并收录至车库，永久保留涂装与改装件。';
      return page(x.name, hero(photo(x.id), x.name) + `<div class="line">${esc(tr(CAR_CAT_ZH, x.cat))}</div><div class="price">${money(x.price)}</div>` +
        btn('购买 · ' + money(x.price), `confirm2(this, () => ask('garage','buy','${x.id}','正在购买'), '再次点击确认购买')`) +
        `<div class="note">${deliverNote}</div>`, bank());
    }
    if (h[0] === 'tune') {  // the workshop (v1.21): engine, brakes, tires, body
      const x = mine[Number(h[1])];
      if (!x || !x.tune) return page('已失效', '<div class="empty">该车辆已被移除。</div>');
      const ok = x.near || x.in;
      return page('性能工坊', `<div class="price">${esc(x.name)}</div>` + (C.tunes || []).map((t, k) => {
        const now = x.tune[k], next = t.steps[now];
        return `<div class="sec">${esc(t.name)}${t.steps.length > 1 ? ` · ${now} / ${t.steps.length}` : now ? ' · 已安装' : ''}</div>` + (now ? `<div class="line">${esc(t.steps[now - 1][1])}</div>` : '') +
          (next && ok ? btn(`${esc(next[1])} · ${money(next[0])}`, `confirm2(this, () => ask('garage','tune','${x.i}:${x.key}:${t.id}','正在施工'), '再次点击确认付款')`, 'sv-outline') : next ? `<div class="line">下一级：${esc(next[1])}，${money(next[0])}</div>` : '');
      }).join('') + (ok ? '' : '<div class="note">站在车旁或将车辆停入你的车库后，即可在此进行性能改装。</div>'), bank());
    }
    if (h[0] === 'mycar') {
      const x = mine[Number(h[1])];
      if (!x) return page('已失效', '<div class="empty">该车辆已被移除。</div>');
      if (x.wrecked)  // insurance (v1.9): a wreck comes back only through a claim
        return page(x.name, hero(photo(x.key), x.name) + `<div class="line">${esc(x.model)}</div><div class="price">已损毁</div>` +
          btn('申请保险理赔 · ' + money(x.claim), `confirm2(this, () => ask('garage','claim','${x.i}:${x.key}','正在理赔'), '再次点击确认理赔')`) +
          '<div class="note">车辆将修好后直接送至你身旁，完整保留涂装与改装件。理赔费为车价的 5%，最低 $500。</div>', bank());
      const kept = x.in ? (C.garages || []).find((g) => g.id === x.in) : null;
      const car = `${x.i}:${x.key}`;
      return page(x.name, hero(photo(x.key), x.name) + (x.model === x.name ? '' : `<div class="line">${esc(x.model)}</div>`) + `<div class="price">${esc(x.where)}</div>` +
        (x.near ? btn('改装店', `openShop('${car}')`) : '') +
        (x.tune && (x.near || x.in) ? row('#tune/' + x.i, '性能工坊', x.tune.some((v) => v) ? '已调校' : '引擎、刹车、轮胎、车身') : '') +
        (kept ? btn('前往 ' + kept.name, `ask('garages','go',${JSON.stringify(kept.id).replace(/"/g, '&quot;')},'正在前往')`) : '') +
        (x.far ? btn('前往车辆位置', `ask('garage','go','${car}','正在前往')`, x.near || kept ? 'sv-outline' : '') : '') +
        btn('召唤到身旁', `ask('garage','bring','${car}','正在召唤')`, kept || x.near || x.far ? 'sv-outline' : '') +
        (!x.papers && x.papersFee > 0 ? btn('补办合法手续 · ' + money(x.papersFee), `confirm2(this, () => ask('garage','papers','${car}','正在办理手续'), '再次点击确认付款')`, 'sv-outline') : '') +
        btn('出售 · ' + money(x.sells), `confirm2(this, () => ask('garage','sell','${x.i}:${x.key}','正在出售'), '再次点击确认出售')`, 'sv-outline') +
        `<div class="note">${x.near ? '' : '上车或站到车旁即可打开改装店。'}${x.kind === 1 ? '“召唤到身旁”会将船只投放至附近开阔水域。' : ''}` +
        `${x.papers ? '按购入价的 60% 回收（低价入手时可能略高）。' : '街头抢来的无证车辆视为赃车，仅按原价 10% 回收（上限 $100,000）。' + (x.papersFee > 0 ? '补办手续后即可转为合法名下车辆。' : '')}</div>`, bank());
    }
    if (h[0] === 'cat') {
      const list = dealer.filter((x) => x.cat === h[1]).sort((a, b) => a.price - b.price);
      return page(tr(CAR_CAT_ZH, h[1]), list.map((x) => card({ href: '#car/' + x.id, photo: photo(x.id), title: x.name, price: money(x.price), line: tr(CAR_CAT_ZH, x.cat) })).join(''), `共 ${list.length} 款车型`);
    }
    if (h[0] === 'garage')
      return page('我的车库', mine.map((x) => card({ href: '#mycar/' + x.i, photo: photo(x.key), title: x.name, price: x.where, line: x.model === x.name ? '' : x.model })).join('') ||
        none('购买的车辆无论停在哪里都会显示在此处，一键即可召唤到身旁。', '浏览车行'), bank());
    const cats = groups(dealer, 'cat');
    page('车辆', row('#garage', '我的车库', mine.length) + '<div class="sec">车行</div>' +
      [...cats].map(([k, v]) => row('#cat/' + encodeURIComponent(k), tr(CAR_CAT_ZH, k), v.length)).join(''), bank());
  },

  // ---- Furniture ----
  furniture(h) {
    // What a piece is for once it's placed (the mod's own rules: homes.cpp isBedModel, seatWord, wardrobeWord)
    const furnUse = (x) => {
      const m = (x.id + ' ' + x.name).toLowerCase();
      if (x.id.includes('_bed_') && !x.id.includes('dog_bed') && !x.id.includes('crib')) return '床具：可在此睡至天亮，或白天小憩（按 E / 十字键右）。';
      if (!/wardrobe|drawers_unit|cabinet_drawers|dresser|closet|armoire|drawer_/.test(x.id) || /tool_drawer|rob_drawers|rub_drawers|plastic/.test(x.id)) {
        if (x.cat === 'Chairs' || x.cat === 'Sofas' || (/sofa|chair|stool|bench|couch|seat|settee|lounger/.test(m) && !/wheelchair|chairlift|highchair|massage/.test(m)))
          return '座椅：可坐下休息（按 E / 十字键右）。';
        return '';
      }
      return '衣柜：可更换已保存的穿搭，或长按保存当前服装（按 E / 十字键右）。';
    };
    if (!FURN) { page('家具', '<div class="empty">正在打开家具展厅…</div>'); loadFurniture(); return; }
    const all = FURN;
    const where = C.inHome ? `当前选购房产：${C.inHome}` : '请先进入你的任意一处房产再选购';
    const pic = (x) => APP.photos + x.id + '.jpg';
    const enc = encodeURIComponent;
    // one tile a design: its first colour's picture, what it costs, how many colours
    const designs = (list) => [...groups(list, 'design').values()];
    const name = (v) => v.length > 1 ? v[0].name.replace(/, [^,]*$/, '') || v[0].name : v[0].name;
    if (h[0] === 'item') {
      const x = all.find((y) => y.id === h[1]);
      if (!x) return page('已失效', '');
      const same = all.filter((y) => y.design === x.design && y.kind === x.kind);
      let b = hero(pic(x), x.name) + `<div class="line">${esc(tr(FURN_KIND_ZH, x.kind))}</div><div class="price">${money(x.price)}</div>`;
      b += C.inHome
        ? btn('房间内预览', `seeInRoom('${x.id}')`) + btn('购买 · ' + money(x.price), `confirm2(this, () => ask('homes','furn','${x.id}','正在购买'), '再次点击确认购买')`, 'sv-outline')
        : '<div class="note">请先进入你的任意一处房产：入内后可先在房间里预览摆放效果再购买。</div>';
      if (same.length > 1) b += `<div class="sec">${same.length} 种款式</div>` + swatches(same, x, (y) => 'item/' + y.id, (y) => y.name);
      if (C.inHome) b += '<div class="note">可先在房间内预览实际位置并当场购买；在此直接购买会存入仓库，随后在<b>室内布置</b>中摆放即可。</div>';
      const use = furnUse(x);
      if (use) b += '<div class="note">' + use + '</div>';
      page(x.name, b, where);
      return;
    }
    if (h[0] === 'kind') {
      const list = designs(all.filter((x) => x.cat === h[1] && x.kind === h[2]));
      const wall = WALL_OF.has(h[2]);  // pictures, posters, books: known by how they look, three across
      return page(tr(FURN_KIND_ZH, h[2]), tiles(list.map((v) => tile({ href: '#item/' + v[0].id, photo: pic(v[0]), title: wall ? '' : name(v), price: money(v[0].price), line: v.length > 1 ? `${v.length} 种款式` : '' })), wall ? 'three' : ''),
        `共 ${list.length} 种设计 · ${where}`);
    }
    const front = (v, k) => v.find((x) => x.id === FRONTS[k]) || v[Math.floor(v.length / 2)];
    if (h[0] === 'cat') {
      const kinds = groups(all.filter((x) => x.cat === h[1]), 'kind');
      return page(tr(FURN_CAT_ZH, h[1]), tiles([...kinds].map(([k, v]) => tile({ href: `#kind/${enc(h[1])}/${enc(k)}`, photo: pic(front(v, k)), title: tr(FURN_KIND_ZH, k), line: `${designs(v).length} 种设计` }))), where);
    }
    const cats = groups(all, 'cat');
    page('家具', tiles([...cats].map(([k, v]) => tile({ href: '#cat/' + enc(k), photo: pic(front(v, k)), title: tr(FURN_CAT_ZH, k), line: `${v.length} 件` }))), `共 ${all.length.toLocaleString('en-US')} 件 · ${where}`);
  },

  // ---- Rearrange House: starts the free camera (the game does the rest) ----
  rearrange(h) {
    if (!C.inHome) return page('室内布置', '<div class="empty">请先进入你的任意一处房产。</div>');
    const st = C.storage || [];
    page('室内布置',
      btn('开始布置', `startRearrange()`) +
      `<div class="note">手机将退回主屏幕，请收起手机（按 B，键盘按 R）。随后进入自由镜头模式：可移动、旋转或收起屋内任意家具（含房屋自带家具），也可取出已购家具进行摆放。</div>` +
      `<div class="sec">家具仓库 · ${st.length}</div>` +
      (st.map((x) => `<div class="row"><span class="grow">${esc(x.name)}</span><span class="r">${x.house ? '房屋自带' : '已购买'}</span></div>`).join('') ||
        '<div class="empty">仓库空空如也。购买的家具都会暂存在这里。</div>') +
      `<div class="sec">操作说明</div><div class="note">` +
      '移动视角：左摇杆（WASD）。上升 / 下降：RT / LT（空格 / Q）。环顾：右摇杆（鼠标）。<br>' +
      'A（回车 / 左键）：拾取或放下。LB / RB（Z / X）：旋转家具。<br>' +
      'X（Delete）：收入仓库。Y（Tab）：打开仓库。B（Esc）：放回原位或结束布置。</div>', C.inHome);
  },

  // ---- Businesses ----
  biz(h) {
    const all = C.biz || [];
    if (h[0] === 'books') return booksView(h);
    if (h[0] === 'place') {
      const x = all.find((y) => y.id === h[1]);
      if (!x) return page('已失效', '');
      const id = JSON.stringify(x.id).replace(/"/g, '&quot;');
      let b = hero(APP.photos + x.id + '.jpg', x.name) + `<div class="line">${esc(tr(BIZ_CAT_ZH, x.cat))} · ${esc(x.area)}</div>` +
        `<div class="price">${x.owned ? '已拥有' : money(x.price)}</div><div class="note">每个游戏日午夜约可向 BuckMe 结算 ${money(x.income)} 收益${eco().mode ? '（已扣除运营成本，受周末与行情波动影响）' : ''}。</div>` + market(x.area);
      if (x.owned) {
        if (x.costs) b += `<div class="line">日营收 ${money(x.takes)} · 日成本 ${money(x.costs)}</div>`;
        b += owesLine('biz', x);
        // more to do (v1.13): upgrades, restock runs
        b += `<div class="line">等级 ${x.lvl || 0} / 3${x.boost ? ` · 已补货，剩余 ${x.boost} 天` : ''}</div>`;
        // v1.17: rating and delivery shifts (worked at the business's door, not here)
        const rep = x.rep == null ? 30 : x.rep, pct = rep - 30;
        b += `<div class="line">评分 ${'★'.repeat(Math.floor(rep / 10))}${rep % 10 >= 5 ? '½' : ''} ${(rep / 10).toFixed(1)} / 5 · 收入 ${pct >= 0 ? '+' : ''}${pct}%</div>`;
        const pr = x.prices == null ? 1 : x.prices;
        b += `<div class="line">定价：${['低价', '标准', '高价'][pr]}${pr === 0 ? ' · 收入 -15%，顾客好评（每日 +0.1 星）' : pr === 2 ? ' · 收入 +20%，顾客不满（每日 -0.1 星）' : ''}</div>`;
        if (x.shift) b += `<div class="note">配送班次：${esc(x.shift)}。请跟随地图标记。</div>`;
        else b += `<div class="note">打工配送：在店铺门前长按 E（手柄十字键右）开启配送班次。准时送达订单可提升评分并增加收入。</div>`;
        if (x.run) b += `<div class="note">补货任务：${esc(x.run)}。请跟随地图上的粉色厢式货车。</div>`;
        b += btn('前往此处', `ask('biz','go',${id},'正在前往')`);
        if (x.run) b += btn('取消补货', `confirm2(this, () => ask('biz','cancelrun',${id},'正在取消'), '再次点击确认取消')`, 'sv-outline');
        else if (!x.boost && !x.mgr) b += btn('补货任务 · 3 天内收入 +50%', `ask('biz','restock',${id},'正在启动')`, 'sv-outline');
        b += [0, 1, 2].filter((k) => k !== pr).map((k) => btn(`设为${['低价', '标准价', '高价'][k]}`, `ask('biz','price${k}',${id},'正在调整定价')`, 'sv-outline')).join('');
        b += x.mgr ? `<div class="line">经理：自动保持满货，${x.wage ? `每日薪资 ${money(x.wage)}` : '抽取 25% 收入'}</div>` + btn('解雇经理', `confirm2(this, () => ask('biz','fire',${id},'正在解雇'), '再次点击确认解雇')`, 'sv-outline')
                   : btn('聘请经理 · 自动补货 · ' + (x.wage ? '每日 ' + money(x.wage) : '抽成 25%'), `confirm2(this, () => ask('biz','hire',${id},'正在聘请'), '再次点击确认聘请')`, 'sv-outline');
        if (x.up) b += btn('升级 · ' + money(x.up) + ' · 收入 +20%', `confirm2(this, () => ask('biz','upgrade',${id},'正在升级'), '再次点击确认升级')`, 'sv-outline');
        b += btn('出售 · ' + money(x.sells || 0), `confirm2(this, () => ask('biz','sell',${id},'正在出售'))`, 'sv-destructive');
      } else {
        b += btn('购买 · ' + money(x.price), `confirm2(this, () => ask('biz','buy',${id},'正在购买'), '再次点击确认购买')`) + loanBtn('biz', 'loan', x, id) + btn('前往此处', `ask('biz','go',${id},'正在前往')`, 'sv-outline') +
          btn(x.map ? '从地图取消标记' : '在地图上标记', `ask('biz','map',${id},'正在标记')`, 'sv-outline');
      }
      return page(x.name, b, bank());
    }
    if (h[0] === 'mine') return page('我的商业', all.filter((x) => x.owned).map(bizCard).join('') || none('已购产业将显示在这里：可调整定价、升级店铺、聘请经理或接取配送任务。'), `每日 ${money(C.bizIncome || 0)}`);
    if (h[0] === 'cat') {
      const list = all.filter((x) => !x.owned && x.cat === h[1]).sort((a, b) => a.price - b.price);
      return page(tr(BIZ_CAT_ZH, h[1]), list.map(bizCard).join(''), `共 ${list.length} 处在售`);
    }
    const cats = groups(all.filter((x) => !x.owned), 'cat');
    page('商业', row('#mine', '我的商业', all.filter((x) => x.owned).length) + booksRow() + `<div class="sec">在售产业</div>` +
      [...cats].map(([k, v]) => row('#cat/' + encodeURIComponent(k), tr(BIZ_CAT_ZH, k), v.length)).join(''), `日收入 ${money(C.bizIncome || 0)} · ${bank()}`);
  },
};

// ---- Boutique: the game's whole wardrobe catalogue, the pieces no store sells too, into the wardrobe of the lead you play ----
let CL = null;  // clothes.json, read once: [{i item, n name, c category, w 'M' or 'F', p price}]
async function loadClothes() {
  try { CL = JSON.parse(await readData('clothes')); } catch (e) { CL = []; phone.log('clothes: ' + e); }
  // "Bucket Hat (Black Woven)": the piece, and its colour (v1.21: one tile a piece, its colours on its page)
  for (const x of CL) { const m = /^(.*\S)\s*\(([^()]*)\)$/.exec(x.n); x.b = m ? m[1] : x.n; x.col = m ? m[2] : ''; }
  render();
}
const LEAD = { M: '杰森', F: '露西娅' };
const RACKS = ['T-Shirts & Tops', 'Shirts', 'Dresses', 'Jackets & Coats', 'Hoodies', 'Sweatshirts', 'Vests & Gilets', 'Sports Tops', 'Pants', 'Shorts', 'Skirts', 'Leggings', 'Shoes', 'Socks', 'Swimsuits', 'Bras & Bikini Tops',
  'Bikini Bottoms & Leggings', 'Leggings & Briefs', 'Unitards & Suits', 'Hats & Caps', 'Glasses', 'Watches', 'Necklaces & Chains', 'Earrings & Piercings', 'Bracelets', 'Rings', 'Grills', 'Gloves', 'Headphones & Earbuds', 'Masks', 'Helmets', 'Body Armor'];
VIEWS.boutique = function (h) {
  if (!CL) { page('精品店', '<div class="empty">正在打开衣架…</div>'); loadClothes(); return; }
  const who = C.clothesWho || '';
  const playing = who ? `当前购物角色：${LEAD[who]}` : '请切换为杰森或露西娅后再购买';
  if (h[0] === 'piece') {
    const x = CL.find((y) => y.i === h[1]);
    if (!x) return page('已失效', '');
    const mine = x.w === who;
    if (x.o) {  // from a clothes pack: Vice Living keeps it, so it's put on and taken off here
      const got = (C.clothesMine || []).includes(x.i), on = (C.clothesOn || []).includes(x.i);
      return page(x.n, hero(APP.photos + x.i + '.jpg', x.n) + `<div class="line">${esc(tr(CLOTHES_CAT_ZH, x.c))} · ${LEAD[x.w]}专属</div>` +
        (got ? `<div class="price">${on ? '穿着中' : '已拥有'}</div>` : `<div class="price">${money(x.p)}</div>`) + (x.d ? `<div class="line">${esc(x.d)}</div>` : '') +
        (!mine ? `<div class="note">这是${LEAD[x.w]}的服装。请切换为${LEAD[x.w]}后再${got ? '穿戴' : '购买'}。</div>`
          : !got ? btn('试穿', `tryOn('${x.i}')`) + btn('购买 · ' + money(x.p), `confirm2(this, () => ask('clothes','buy','${x.i}','正在购买'), '再次点击确认购买')`, 'sv-outline')
          : on ? btn('脱下', `ask('clothes','takeoff','${x.i}','正在换装')`, 'sv-outline') : btn('穿上', `ask('clothes','wear','${x.i}','正在换装')`)) +
        '<div class="note">原创限定款式：商店无售，且未替换任何原版服装，读档或切换角色后仍会保留。</div>', bank());
    }
    const same = CL.filter((y) => !y.o && y.w === x.w && y.c === x.c && y.b === x.b);
    const got = (C.clothesMine || []).includes(x.i), worn = same.filter((y) => (C.clothesMine || []).includes(y.i));
    page(x.b, hero(APP.photos + x.i + '.jpg', x.n) + `<div class="line">${x.col ? `<b>${esc(x.col)}</b> \u00b7 ` : ''}${esc(tr(CLOTHES_CAT_ZH, x.c))} \u00b7 ${LEAD[x.w]}专属</div><div class="price">${got ? '已拥有' : money(x.p)}</div>` +
      (!mine ? `<div class="note">这是${LEAD[x.w]}的服装。请切换为${LEAD[x.w]}后再购买。</div>`
        : got ? btn('穿上', `ask('clothes','wear','${x.i}','正在换装')`)
        : btn('试穿', `tryOn('${x.i}')`) + btn('购买 \u00b7 ' + money(x.p), `confirm2(this, () => ask('clothes','buy','${x.i}','正在购买'), '再次点击确认购买')`, 'sv-outline')) +
      (same.length > 1 ? `<div class="sec">${same.length} 种配色${worn.length && mine ? ` \u00b7 已拥有 ${worn.length} 种` : ''}</div>` + swatches(same, x, (y) => 'piece/' + y.i, (y) => y.col || y.n) : '') +
      '<div class="note">“试穿”可先上身预览效果，离开试衣间后会自动换回原服装。购买后自动存入衣柜，可在此处、家中衣柜或服装店随时换穿。</div>', bank());
    return;
  }
  if (h[0] === 'cat') {
    const list = [...groups(CL.filter((x) => x.w === h[1] && x.c === h[2] && !x.o), 'b')].sort((a, b) => a[0].localeCompare(b[0]));
    return page(tr(CLOTHES_CAT_ZH, h[2]), tiles(list.map(([b, v]) => tile({ href: '#piece/' + v[0].i, photo: APP.photos + v[0].i + '.jpg', title: b, price: money(v[0].p), line: v.length > 1 ? `${v.length} 种配色` : '' }))),
      `${LEAD[h[1]]} · 共 ${list.length} 款 · ${bank()}`);
  }
  if (h[0] === 'own') {
    const tag = (x) => (C.clothesOn || []).includes(x.i) ? '穿着中' : (C.clothesMine || []).includes(x.i) ? '已拥有' : money(x.p);
    const list = CL.filter((x) => x.o && x.w === h[1]);
    return page('原创限定', tiles(list.map((x) => tile({ href: '#piece/' + x.i, photo: APP.photos + x.i + '.jpg', title: x.n, price: tag(x) }))), `${LEAD[h[1]]} · ${bank()}`);
  }
  if (h[0] === 'who') {
    const cats = groups(CL.filter((x) => x.w === h[1] && !x.o), 'c'), at = (k) => (RACKS.indexOf(k) + 1) || 99;
    return page(LEAD[h[1]] + '的服装', tiles([...cats].sort((a, b) => at(a[0]) - at(b[0]) || a[0].localeCompare(b[0])).map(([k, v]) =>
      tile({ href: '#cat/' + h[1] + '/' + encodeURIComponent(k), photo: APP.photos + v[Math.floor(v.length / 2)].i + '.jpg', title: tr(CLOTHES_CAT_ZH, k), line: `${v.length} 件` }))), playing);
  }
  const order = who === 'F' ? ['F', 'M'] : ['M', 'F'];
  const own = order.map((w) => [w, CL.filter((x) => x.o && x.w === w).length]).filter(([, n]) => n);
  page('精品店', (own.length ? '<div class="sec">原创限定</div>' + own.map(([w, n]) => row('#own/' + w, LEAD[w] + '的原创限定', n)).join('') + '<div class="sec">全套衣橱</div>' : '') + order.map((w) => row('#who/' + w, LEAD[w] + '的服装', CL.filter((x) => x.w === w).length)).join('') +
    '<div class="note">收录游戏全部服装目录，包含商店未售款式。购买后将直接存入当前操作主角的衣柜。</div>', playing + ' · ' + bank());
};

// ---- Pets (2026-12-20): animals for your homes, shared by Jason and Lucia ----
let PL = null;  // pets.json, read once: [{m model, n name, c category, p price, f fights}]
async function loadPets() {
  try { PL = JSON.parse(await readData('pets')); } catch (e) { PL = []; phone.log('pets: ' + e); }
  render();
}
const PET_CATS = ['Dogs', 'Cats', 'Birds', 'Small Pets', 'Reptiles', 'Farm'];
// Naming (asked 2026-12-20): before buying, or any time after. The name page has a text box (a keyboard types into it once
// it's pressed) and a letter grid for the D-pad / controller, plus ready names to pick from.
let PET_DRAFT = {};  // 'buy:<model>' or 'pet:<i>' -> the name being made
const PET_IDEAS = ['Max', 'Luna', 'Rocky', 'Bella', 'Duke', 'Daisy', 'Bruno', 'Coco', 'Zeus', 'Roxy', 'Tank', 'Lola', 'Biscuit', 'Peanut', 'Mango', 'Kiwi', 'Buddy', 'Scout', 'Pepper', 'Mochi', 'Ziggy', 'Clover', 'Sunny', 'Pickles'];
const petClean = (v) => String(v || '').replace(/[^A-Za-z0-9 '\-]/g, '').replace(/ {2,}/g, ' ').replace(/^ /, '').slice(0, 16);
function petSet(key, v) { PET_DRAFT[key] = petClean(v); const n = document.getElementById('pet-name'); if (n) n.textContent = PET_DRAFT[key] || '—'; const t = document.getElementById('pet-type'); if (t && t.value !== PET_DRAFT[key]) t.value = PET_DRAFT[key]; }
function petKey(key, ch) {
  const v = PET_DRAFT[key] || '';
  if (ch === '<') return petSet(key, v.slice(0, -1));
  if (ch === '_') return petSet(key, v + ' ');
  // the first letter, and the first after a space, in capitals
  petSet(key, v + (v === '' || v.endsWith(' ') ? ch.toUpperCase() : ch.toLowerCase()));
}
function petDone(key) {
  const name = (PET_DRAFT[key] || '').trim();
  if (key.startsWith('pet:')) return askBack('pets', 'rename', key.slice(4) + ':' + name, name ? '正在命名为 ' + name : '正在随机取名');
  history.back();  // to the page it was opened from: a step forward made Back come here again
}
VIEWS.pets = function (h) {
  if (!PL) { page('宠物', '<div class="empty">正在打开宠物店…</div>'); loadPets(); return; }
  const mine = C.pets || [];
  const photo = (m) => APP.photos + m + '.jpg';
  if (h[0] === 'name') {  // name/<buy|pet>/<model|i>
    const key = h[1] + ':' + h[2];
    if (PET_DRAFT[key] === undefined) PET_DRAFT[key] = h[1] === 'pet' ? ((mine.find((y) => String(y.i) === h[2]) || {}).n || '') : '';
    const letters = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'.split('');
    let b = `<div class="hero-name" id="pet-name" style="font-size:28px;font-weight:700;text-align:center;margin:8px 0 4px">${esc(PET_DRAFT[key] || '—')}</div>` +
      `<input id="pet-type" maxlength="16" value="${esc(PET_DRAFT[key] || '')}" placeholder="输入英文名字（键盘）" style="width:100%;font-size:18px;padding:8px;margin-bottom:8px" oninput="petSet('${key}', this.value)">` +
      '<div style="display:grid;grid-template-columns:repeat(7,1fr);gap:4px">' +
      letters.map((c) => `<button class="sv-outline" style="padding:8px 0;font-size:18px" onclick="petKey('${key}','${c}')">${c}</button>`).join('') +
      `<button class="sv-outline" style="padding:8px 0;font-size:14px" onclick="petKey('${key}','_')">空格</button>` +
      `<button class="sv-outline" style="padding:8px 0;font-size:14px;grid-column:span 2" onclick="petKey('${key}','<')">⌫ 删除</button></div>` +
      btn('完成', `petDone('${key}')`) +
      '<div class="sec">或从预设中选择</div>' + PET_IDEAS.map((n) => btn(n, `petSet('${key}','${n}');petDone('${key}')`, 'sv-outline')).join('') +
      '<div class="note">仅支持英文字母、数字、空格与连字符；留空将自动随机取名。</div>';
    return page('宠物取名', b);
  }
  // Coats (v1.21): each kind's own looks, as pictures. A photo that isn't there falls back to its number.
  const coats = (m, n, on, href) => tiles([...Array(n).keys()].map((k) => tile({ href: href(k), act: `event.preventDefault(); picked = '${href(k)}'; location.replace(picked)`,
    photo: photo(m + '.' + k), title: '毛色 ' + (k + 1), mark: String(k + 1), bare: true, on: k === on })), 'swatches');
  if (h[0] === 'groom') {  // groom/<i>/<coat>
    const x = mine.find((y) => String(y.i) === h[1]), k = x && PL.find((y) => y.m === x.m);
    if (!k) return page('已失效', '');
    const on = h[2] === undefined ? Math.max(0, x.o) : Number(h[2]);
    return page('宠物美容', hero(photo(x.m + '.' + on), x.n, photo(x.m)) + `<div class="price">毛色 ${on + 1}</div>` +
      (on === x.o ? '<div class="note">' + esc(x.n) + ' 当前正是此毛色。</div>' : btn('更换此毛色 · $120', `confirm2(this, () => ask('pets','coat','${x.i}:${on}','正在前往美容店'), '再次点击确认付款')`)) +
      `<div class="sec">${k.o} 种毛色</div>` + coats(x.m, k.o, on, (c) => `#groom/${x.i}/${c}`), bank());
  }
  if (h[0] === 'move') {  // move/<i>: any home of yours
    const x = mine.find((y) => String(y.i) === h[1]);
    if (!x) return page('已失效', '');
    return page('为 ' + x.n + ' 搬家', (C.petHomes || []).filter((y) => y[1] !== x.h).map((y) => btn(y[1], `askBack('pets','moveto','${x.i}:${esc(y[0])}','正在搬家')`, 'sv-outline')).join('') ||
      '<div class="empty">你没有其他可供宠物居住的房产。</div>', x.h ? '当前居住：' + x.h : '');
  }
  if (h[0] === 'pet') {
    const x = mine.find((y) => String(y.i) === h[1]);
    if (!x) return page('已失效', '');
    const kind = PL.find((y) => y.m === x.m) || {};
    let b = hero(photo(kind.o > 1 && x.o >= 0 ? x.m + '.' + x.o : x.m), x.n, photo(x.m)) + `<div class="line">${esc(x.k)}</div>` +
      `<div class="price">${x.a ? '正跟随你' : '在 ' + esc(x.h)}</div>` +
      (x.f ? '<div class="note">会协助你参与战斗，且不会受伤。</div>' : '');
    b += x.a ? (x.h ? btn('送 ' + x.n + ' 回家', `ask('pets','home','${x.i}','正在送回家')`) : '<div class="note">还没有房产：买下房产后，' + esc(x.n) + ' 就会住在那里。</div>')
             : btn('叫 ' + x.n + ' 过来', `ask('pets','along','${x.i}','正在呼唤')`);
    if (C.inHome && C.inHome !== x.h) b += btn('搬到 ' + C.inHome, `ask('pets','movehere','${x.i}','正在搬家')`, 'sv-outline');
    if (kind.o > 1) b += row('#groom/' + x.i, '毛色外观', x.o >= 0 ? `${x.o + 1} / ${kind.o}` : `${kind.o} 种可选`);
    if ((C.petHomes || []).some((y) => y[1] !== x.h)) b += row('#move/' + x.i, '搬到其他房产', '');
    b += btn('给 ' + x.n + ' 改名', `PET_DRAFT['pet:${x.i}']=undefined;location.hash='#name/pet/${x.i}'`, 'sv-outline');
    b += btn('送养', `confirm2(this, () => ask('pets','rehome','${x.i}','正在送养'), '再次点击确认送养')`, 'sv-destructive');
    b += '<div class="note">靠近宠物按 E / 十字键右可抚摸它；长按可让它回家或随你同行（最多同时带 3 只）。</div>';
    return page(x.n, b, bank());
  }
  if (h[0] === 'mine') {
    return page('我的宠物', mine.map((x) => card({ href: '#pet/' + x.i, photo: photo(x.m), title: x.n, price: x.a ? '正跟随你' : '在 ' + x.h, line: x.k })).join('') ||
      none('你的宠物都会显示在这里：可改名、送回家或带在身边。', '逛逛宠物店'), `共 ${mine.length} 只宠物`);
  }
  if (h[0] === 'kind') {
    const x = PL.find((y) => y.m === h[1]);
    if (!x) return page('已失效', '');
    const named = PET_DRAFT['buy:' + x.m] || '', coat = x.o > 1 ? Number(h[2] || 0) : '';
    return page(x.n, hero(photo(x.o > 1 ? x.m + '.' + coat : x.m), x.n, photo(x.m)) + `<div class="line">${esc(tr(PET_CAT_ZH, x.c))}</div><div class="price">${money(x.p)}</div>` +
      btn(named ? '名字：' + named : '取个名字', `location.hash='#name/buy/${x.m}'`, 'sv-outline') +
      btn('购买 · ' + money(x.p), `confirm2(this, () => { ask('pets','buy','${x.m}:' + (PET_DRAFT['buy:${x.m}'] || '') + ':${coat}','正在购买'); PET_DRAFT['buy:${x.m}'] = ''; }, '再次点击确认购买')`) +
      (x.o > 1 ? `<div class="sec">${x.o} 种毛色</div>` + coats(x.m, x.o, coat, (c) => `#kind/${x.m}/${c}`) : '') +
      `<div class="note">${x.f ? '会在战斗中站在你这边协助作战。' : ''}它不会受伤，也不会走丢。` +
      (C.inHome ? `它将住在 ${esc(C.inHome)}，现在就会跟随你。` : '它现在就会跟随你，并在你买下第一处房产后入住。') + '</div>', bank());
  }
  if (h[0] === 'cat') {
    const list = PL.filter((x) => x.c === h[1]).sort((a, b) => a.p - b.p || a.n.localeCompare(b.n));
    return page(tr(PET_CAT_ZH, h[1]), list.map((x) => card({ href: '#kind/' + x.m, photo: photo(x.m), title: x.n, price: money(x.p), line: x.f ? '可协助战斗' : '' })).join(''), `共 ${list.length} 种在售 · ${bank()}`);
  }
  const cats = groups(PL, 'c');
  const catOrder = [...PET_CATS.filter((k) => cats.has(k)), ...[...cats.keys()].filter((k) => !PET_CATS.includes(k))];
  page('宠物', row('#mine', '我的宠物', mine.length) + '<div class="sec">宠物商店</div>' +
    catOrder.map((k) => row('#cat/' + encodeURIComponent(k), tr(PET_CAT_ZH, k), cats.get(k).length)).join('') +
    '<div class="note">宠物由杰森与露西娅共同拥有，可住在家中，也可随你同行、同乘车辆，且永不受伤。</div>', bank());
};

// Selling: press twice.
// Buying and selling take two presses: a detail page opens with its first button chosen, so one press too many
// would otherwise spend real BuckMe money.
// After 4 s unpressed the button goes back to what it said, where it is: the whole page used to be drawn again, which
// moved the highlight off it to the page's first button (2026-12-18).
function confirm2(el, fn, text) {
  // The second press has to be a press of its own: not a bounce, nor one press told twice.
  if (el.dataset.armed) { if (Date.now() - Number(el.dataset.armed) >= 300) fn(); return; }
  const was = el.textContent;
  el.dataset.armed = String(Date.now());
  // What comes after the button's first "·" (the price) stays; a button without one says only the new text.
  const price = was.replace(/^(Sell for |出售\s*(?:·\s*)?)/, '· ').split('· ').slice(1).join('· ');
  el.textContent = (text || '再次点击确认出售') + (price ? ' · ' + price : '');
  setTimeout(() => { delete el.dataset.armed; el.textContent = was; }, 6000);
}

load();
// A change in the game (money, a car moved) draws the page again: the highlight stays where it was, on a link by where it
// goes, on a button by its place on the page (buttons have no href: it used to jump to the first one).
setInterval(() => {
  if (busy) return;
  readData('catalog').then((t) => {
    if (C && t === catText) return;
    C = JSON.parse(t); catText = t;
    const a = document.activeElement, f = a && a.getAttribute && a.getAttribute('href'), act = a && a.getAttribute && a.getAttribute('onclick');
    const all = () => [...document.querySelectorAll('#app a, #app button')];
    const on = a ? all().includes(a) : false, y = window.scrollY;
    render();
    // The same button when it's still there. Otherwise the page's first one: after buying a home, the button in the old
    // one's place was "Rent it out" (v1.21).
    const e = f ? document.querySelector(`#app [href="${f}"]`) : on ? sameButton(act) || all()[0] : null;
    // The page kit moves its highlight to [autofocus] once it sees its old element gone (its MutationObserver): e.focus()
    // alone doesn't reach it.
    if (e) { document.querySelectorAll('#app [autofocus]').forEach((x) => x.removeAttribute('autofocus')); e.setAttribute('autofocus', 'keep'); }
    window.scrollTo(0, y);
  }).catch(() => {});
}, 6000);
