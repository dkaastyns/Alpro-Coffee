// BrewTech Smart Cafe  app.js
// Menghubungkan ke backend C++ di http://localhost:8080
// Struktur Data yang digunakan (mengambil dari backend):
// - Queue  : pesanan masuk antrian (FIFO)  dikelola oleh backend C++
// - Stack  : histori undo                  dikelola oleh backend C++
// - D&C    : distribusi pesanan barista    dikelola oleh backend C++
// Tanggung jawab Frontend:
// - Melakukan polling GET /api/state setiap 2 detik
// - Merender UI dari state
// - Mengirim aksi pengguna ke backend melalui fetch()

const API = 'http://localhost:8080';
const POLL_INTERVAL = 2000; // ms

// Status UI Lokal (Bukan Logika Bisnis) 
const ui = {
  cart:          [],
  activityLog:   [],
  backendOnline: false,
  pollTimer:     null,
  lastStateHash: '',   // Mencegah re-render yang tidak perlu
};

const MENU_TAGS = {
  'Iced Latte':        ['Oat Milk', 'Extra Shot'],
  'Americano':         [],
  'Cappuccino':        [],
  'Matcha Latte':      ['Soy Milk'],
  'Caramel Macchiato': ['Caramel Drizzle'],
  'Espresso':          [],
};

// Komunikasi Backend 
async function apiFetch(method, endpoint, body) {
  const opts = {
    method,
    headers: { 'Content-Type': 'application/json' },
  };
  if (body) opts.body = JSON.stringify(body);
  const res = await fetch(API + endpoint, opts);
  if (!res.ok) throw new Error(`HTTP ${res.status}`);
  return res.json();
}

// Poll /api/state 
async function pollState() {
  try {
    const state = await apiFetch('GET', '/api/state');
    setBackendStatus(true);
    const hash = JSON.stringify(state);
    if (hash !== ui.lastStateHash) {
      ui.lastStateHash = hash;
      renderFromState(state);
    }
  } catch {
    setBackendStatus(false);
  }
}

function startPolling() {
  pollState(); // immediate first call
  ui.pollTimer = setInterval(pollState, POLL_INTERVAL);
}

// Backend status indicator 
function setBackendStatus(online) {
  if (ui.backendOnline === online) return;
  ui.backendOnline = online;

  const el    = document.getElementById('backend-status');
  const label = el.querySelector('.status-label');

  if (online) {
    el.className = 'flex items-center gap-2 px-3 py-1.5 rounded-full text-xs font-bold border transition-colors duration-300 border-green-200 bg-green-50 text-green-600';
    label.textContent = 'Online';
    // Hide the instruction banner once backend is reachable
    const banner = document.getElementById('backend-banner');
    if (banner) banner.classList.add('-translate-y-full');
  } else {
    el.className = 'flex items-center gap-2 px-3 py-1.5 rounded-full text-xs font-bold border transition-colors duration-300 border-red-200 bg-red-50 text-red-600';
    label.textContent = 'Offline';
  }
}

// Render from backend state 
function renderFromState(state) {
  renderAntrian(state.preparing, state.ready);
  renderBarista(state.baristas);
  renderStats(state.stats);
}

// ANTRIAN view 
function renderAntrian(preparing, ready) {
  // Preparing grid
  const prepGrid = document.getElementById('preparing-grid');
  if (!preparing || preparing.length === 0) {
    prepGrid.innerHTML = '<div class="col-span-full text-center text-coffee-800/40 py-10 text-sm">Tidak ada pesanan yang sedang disiapkan</div>';
  } else {
    prepGrid.innerHTML = preparing.map(o => `
      <div class="bg-white rounded-2xl flex items-center justify-center aspect-square text-3xl font-black text-coffee-800 shadow-sm border border-coffee-100 animate-slide-up" title="Pesanan #${o.num}">${o.num}</div>
    `).join('');
  }

  // Ready cards
  const readyGrid = document.getElementById('ready-grid');
  if (!ready || ready.length === 0) {
    readyGrid.innerHTML = '<div class="col-span-full text-center text-coffee-800/40 py-10 text-sm">Belum ada pesanan siap</div>';
  } else {
    readyGrid.innerHTML = ready.map(o => `
      <div class="bg-white rounded-2xl p-5 flex flex-col items-center justify-center gap-1 shadow-md animate-pop">
        <div class="text-xs font-bold text-coffee-800/40 tracking-widest uppercase">ORDER</div>
        <div class="text-5xl font-black text-coffee-900">${o.num}</div>
      </div>
    `).join('');
  }
}

// BARISTA view 
function renderBarista(baristas) {
  const container = document.getElementById('barista-columns');
  if (!baristas) return;

  container.innerHTML = baristas.map(barista => {
    const activeOrders = barista.orders || [];
    const badgeClass   = activeOrders.length === 0 ? 'zero' : '';

    const ticketsHtml = activeOrders.length === 0
      ? '<div class="text-center text-coffee-800/40 text-sm py-10">Tidak ada pesanan aktif</div>'
      : activeOrders.map(order => renderTicket(order)).join('');

    return `
      <div class="bg-coffee-canvas border border-coffee-soft rounded flex flex-col pb-4">
        <div class="flex items-center justify-between px-6 py-5 border-b border-coffee-soft mb-5">
          <div class="text-2xl font-bold text-coffee-text">${escHtml(barista.name)}</div>
          <div class="barista-badge ${badgeClass}">${activeOrders.length} Aktif</div>
        </div>
        ${ticketsHtml}
      </div>
    `;
  }).join('');
}

function renderTicket(order) {
  const typeClass  = order.type === 'Dine In' ? 'dine-in' : 'to-go';
  const isProc     = order.status === 'processing';
  const ticketCls  = isProc ? 'order-ticket processing' : 'order-ticket';

  const itemsHtml = (order.items || []).map((item, i) => {
    const tags    = MENU_TAGS[item.name] || [];
    const tagsHtml = tags.length
      ? `<div class="flex flex-wrap gap-1.5 mt-1">${tags.map(t => `<span class="text-[10px] bg-coffee-dark text-white px-2 py-0.5 font-semibold tracking-wide">${escHtml(t)}</span>`).join('')}</div>`
      : '';
    return `
      <div class="flex items-start gap-3 text-sm">
        <div class="w-7 h-7 bg-gray-200 flex items-center justify-center text-sm font-bold text-coffee-text shrink-0">${i + 1}</div>
        <div>
          <div class="font-bold text-coffee-text text-base">${escHtml(item.name)}</div>
          ${tagsHtml}
        </div>
      </div>
    `;
  }).join('');

  const timeLabel = timeAgo(order.timestamp);
  const tableInfo = order.type === 'Dine In'
    ? `Meja ${String(order.num % 20 + 1).padStart(2, '0')}`
    : 'Takeaway';

  const btnHtml = isProc
    ? `<button class="w-full py-3 bg-coffee-teal text-white font-bold text-sm transition-all duration-200 hover:bg-coffee-teal-hover active:scale-95 disabled:bg-coffee-soft disabled:text-gray-500 disabled:active:scale-100" disabled>⏳ Memproses...</button>`
    : `<button class="w-full py-3 bg-coffee-teal text-white font-bold text-sm transition-all duration-200 hover:bg-coffee-teal-hover active:scale-95 disabled:bg-coffee-soft disabled:text-gray-500 disabled:active:scale-100" onclick="processOrder('${escHtml(order.id)}')"><svg class=\"w-4 h-4 inline-block mr-1\" fill=\"none\" stroke=\"currentColor\" viewBox=\"0 0 24 24\"><path stroke-linecap=\"round\" stroke-linejoin=\"round\" stroke-width=\"2\" d=\"M5 13l4 4L19 7\"></path></svg> Proses Pesanan</button>`;

  return `
    <div class="${ticketCls}" id="ticket-${escHtml(order.id)}">
      <div class="flex items-center justify-between mb-2">
        <div class="text-2xl font-bold text-coffee-text">#${String(order.num).padStart(3, '0')}</div>
        <div class="ticket-type ${typeClass}">${escHtml(order.type)}</div>
      </div>
      <div class="text-xs font-medium text-gray-500 mb-5 border-b border-coffee-soft pb-4">${tableInfo} • ${timeLabel}</div>
      <div class="flex flex-col gap-3 mb-5">${itemsHtml}</div>
      ${btnHtml}
    </div>
  `;
}

// STATS 
function renderStats(stats) {
  if (!stats) return;
  document.getElementById('stat-total').textContent      = stats.total      ?? 0;
  document.getElementById('stat-processing').textContent = stats.processing ?? 0;
  document.getElementById('stat-done').textContent       = stats.done       ?? 0;
  document.getElementById('stat-revenue').textContent    =
    'Rp ' + ((stats.revenue ?? 0)).toLocaleString('id-ID');
}

// CART 
function addToCart(name, price) {
  ui.cart.push({ name, price });
  renderCart();
  showToast(`✅ ${name} ditambahkan`);
}

function removeFromCart(index) {
  ui.cart.splice(index, 1);
  renderCart();
}

function renderCart() {
  const container = document.getElementById('cart-items');
  const totalEl   = document.getElementById('cart-total');

  if (ui.cart.length === 0) {
    container.innerHTML = '<p class="text-coffee-800/40 text-sm text-center py-8">Belum ada item. Pilih menu di samping.</p>';
    totalEl.textContent = 'Total: Rp 0';
    return;
  }

  container.innerHTML = ui.cart.map((item, i) => `
    <div class="flex items-center justify-between p-3 bg-coffee-50 rounded-xl animate-slide-up">
      <span class="text-sm font-bold text-coffee-800">${escHtml(item.name)}</span>
      <span class="text-xs font-semibold text-coffee-800/60">Rp ${item.price.toLocaleString('id-ID')}</span>
      <button class="text-red-500 hover:bg-red-100 p-1.5 rounded-xl transition-colors" onclick="removeFromCart(${i})" title="Hapus">✕</button>
    </div>
  `).join('');

  const total = ui.cart.reduce((s, i) => s + i.price, 0);
  totalEl.textContent = `Total: Rp ${total.toLocaleString('id-ID')}`;
}

// PLACE ORDER 
async function placeOrder() {
  if (ui.cart.length === 0) {
    showToast('⚠️ Keranjang masih kosong!');
    return;
  }
  if (!ui.backendOnline) {
    showToast('❌ Backend tidak terhubung. Jalankan ./cafe_server terlebih dahulu.');
    return;
  }

  const typeEl    = document.querySelector('input[name="orderType"]:checked');
  const orderType = typeEl ? typeEl.value : 'Dine In';

  try {
    const result = await apiFetch('POST', '/api/order', {
      items: [...ui.cart],
      type:  orderType,
    });

    ui.cart = [];
    renderCart();

    addLog('green', `Pesanan #${result.num} masuk antrian (${result.type})`);
    showToast(`🎉 Nomor antrian Anda: #${result.num}`);

    // Immediately refresh state
    await pollState();
  } catch (err) {
    showToast('❌ Gagal membuat pesanan: ' + err.message);
  }
}

// PROCESS ORDER 
async function processOrder(orderId) {
  if (!ui.backendOnline) {
    showToast('❌ Backend tidak terhubung.');
    return;
  }

  // Optimistically disable the button
  const btn = document.querySelector(`#ticket-${orderId} .btn-process`);
  if (btn) { btn.disabled = true; btn.textContent = '⏳ Memproses...'; }

  try {
    await apiFetch('POST', '/api/process', { orderId });
    addLog('blue', `Pesanan ${orderId} siap diambil!`);
    showToast(`✅ Pesanan siap diambil!`);
    await pollState();
  } catch (err) {
    showToast('❌ Gagal memproses pesanan: ' + err.message);
    if (btn) { btn.disabled = false; btn.textContent = '<svg class=\"w-4 h-4 inline-block mr-1\" fill=\"none\" stroke=\"currentColor\" viewBox=\"0 0 24 24\"><path stroke-linecap=\"round\" stroke-linejoin=\"round\" stroke-width=\"2\" d=\"M5 13l4 4L19 7\"></path></svg> Proses Pesanan'; }
  }
}

// UNDO ORDER 
async function undoOrder() {
  if (!ui.backendOnline) {
    showToast('❌ Backend tidak terhubung.');
    return;
  }
  try {
    const result = await apiFetch('POST', '/api/undo', {});
    if (result.success) {
      addLog('red', result.message);
      showToast(`↩ ${result.message}`);
      await pollState();
    } else {
      showToast(`⚠️ ${result.message}`);
    }
  } catch (err) {
    showToast('❌ Gagal undo: ' + err.message);
  }
}

// ACTIVITY LOG 
function addLog(color, text) {
  ui.activityLog.unshift({ color, text, time: new Date() });
  if (ui.activityLog.length > 50) ui.activityLog.pop();
  renderLog();
}

function renderLog() {
  const container = document.getElementById('activity-log');
  if (ui.activityLog.length === 0) {
    container.innerHTML = '<div class="text-center text-coffee-800/40 text-sm py-4">Belum ada aktivitas</div>';
    return;
  }
  container.innerHTML = ui.activityLog.map(e => `
    <div class="flex items-start gap-3 p-3 bg-coffee-50 rounded-xl animate-slide-up text-sm border border-coffee-100">
      <div class="text-xs text-coffee-800/40 font-medium w-12 shrink-0 pt-0.5">${formatTime(e.time)}</div>
      <div class="log-dot ${e.color}"></div>
      <div class="flex-1 text-coffee-800 font-medium">${escHtml(e.text)}</div>
    </div>
  `).join('');
}

// VIEW SWITCHING 
function switchView(view) {
  const titleMap = {kiosk:'Kiosk',antrian:'Antrian Pesanan',barista:'Station Barista',manager:'Dashboard Manager'}; document.getElementById('topbar-title').textContent = titleMap[view] || view.toUpperCase();
  document.querySelectorAll('.view-section').forEach(el => { el.classList.add('view-hidden'); el.classList.remove('view-active'); });
  document.querySelectorAll('.nav-item').forEach(el => { el.classList.remove('bg-coffee-dark', 'text-white'); el.classList.add('text-coffee-text'); });
  document.getElementById(`view-${view}`).classList.remove('view-hidden'); document.getElementById(`view-${view}`).classList.add('view-active');
  const activeBtn = document.querySelector(`[data-view="${view}"]`); if(activeBtn) { activeBtn.classList.remove('text-coffee-text'); activeBtn.classList.add('bg-coffee-dark', 'text-white'); }
}

// BANNER 
function dismissBanner() {
  const banner = document.getElementById('backend-banner');
  if (banner) banner.classList.add('-translate-y-full');
}

// TOAST 
let toastTimer = null;
function showToast(msg) {
  const container = document.getElementById('toast-container');
  const toast = document.createElement('div');
  toast.className = 'bg-coffee-dark text-white px-6 py-3 rounded-xl shadow-xl font-medium text-sm flex items-center gap-3 transform translate-y-full opacity-0 transition-all duration-300';
  toast.textContent = msg;
  container.appendChild(toast);
  
  // Animate in
  setTimeout(() => {
    toast.classList.remove('translate-y-full', 'opacity-0');
  }, 10);
  
  // Animate out and remove
  setTimeout(() => {
    toast.classList.add('opacity-0', 'translate-y-2');
    setTimeout(() => toast.remove(), 300);
  }, 3000);
}

// HELP MODAL 
function showHelp() {
  document.getElementById('help-modal').classList.remove('opacity-0', 'pointer-events-none');
}

function closeHelp(e) {
  if (!e || e.target.id === 'help-modal') {
    document.getElementById('help-modal').classList.add('opacity-0', 'pointer-events-none');
  }
}

// HELPERS 
function escHtml(str) {
  return String(str)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

function timeAgo(ts) {
  // ts is a Unix timestamp (seconds) from the C++ backend
  const diff = Math.floor(Date.now() / 1000 - ts);
  if (diff < 60)  return `${diff} detik lalu`;
  if (diff < 3600) return `${Math.floor(diff / 60)} menit lalu`;
  return `${Math.floor(diff / 3600)} jam lalu`;
}

function formatTime(date) {
  return date.toLocaleTimeString('id-ID', { hour: '2-digit', minute: '2-digit' });
}

// INIT 
document.addEventListener('DOMContentLoaded', () => {
  renderCart();
  renderLog();
  startPolling();
  addLog('blue', 'Aplikasi dimulai. Menghubungkan ke backend...');
});
