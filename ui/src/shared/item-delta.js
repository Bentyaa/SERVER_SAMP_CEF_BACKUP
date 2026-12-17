// Use only local, whitelisted images supplied by the inventory or HUD.
export function showItemDelta(item, n) {
  const list = document.getElementById('deltas');
  if (!list || !n) return;
  if (list.children.length >= 4) list.firstChild.remove();
  const card = document.createElement('div');
  card.className = n > 0 ? 'delta' : 'delta loss';
  const title = document.createElement('div');
  title.textContent = (n > 0 ? 'ADDED ' : 'REMOVED ') + Math.abs(n) + 'x';
  card.append(title);
  if (item.image) {
    const img = document.createElement('img');
    img.src = item.image;
    img.alt = item.label;
    card.append(img);
  }
  const name = document.createElement('span');
  name.textContent = item.label;
  card.append(name);
  list.append(card);
  setTimeout(() => card.remove(), 2400);
}
