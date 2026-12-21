// Shrinks the text of a page a little when it does not fit, and reports it.
(async function () {
  await document.fonts.ready;
  await Promise.all([...document.images].map(i => i.complete ? 0 : new Promise(r => { i.onload = i.onerror = r; })));
  const notes = [];
  document.querySelectorAll('.page').forEach((pg, n) => {
    const c = pg.querySelector('.content');
    if (!c) return;
    let s = 1;
    const over = () => c.scrollHeight > c.clientHeight + 1;
    while (over() && s > 0.86) { s = +(s - 0.02).toFixed(2); pg.style.setProperty('--s', s); }
    if (over()) notes.push(`p${n + 1}:OVERFLOW ${c.scrollHeight - c.clientHeight}px`);
    else if (s < 1) notes.push(`p${n + 1}:${s}`);
    else { const r = c.getBoundingClientRect(), l = c.lastElementChild ? c.lastElementChild.getBoundingClientRect().bottom : r.top; notes.push(`p${n + 1}:free ${Math.round(r.bottom - l)}px`); }
  });
  document.body.setAttribute('data-fit', notes.join(' '));
})();
