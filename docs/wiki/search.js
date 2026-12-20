const field = document.querySelector('nav input');
const results = document.querySelector('nav output');
const chapters = document.querySelector('nav details');
const narrow = matchMedia('(max-width: 760px)');
const links = Array.from(chapters.querySelectorAll('a'));
const groups = chapters.querySelectorAll('section');
let first;

function filterWiki() {
    const q = field.value.toLowerCase().trim().replace(/\s+/g, ' ');
    let count = 0, best = 0;
    first = null;
    chapters.open = !!q || !narrow.matches;
    for (const link of links) {
        const [headings, text] = wikiTopics[link.dataset.page];
        const score = !q ? 0 : link.textContent.toLowerCase().includes(q) ? 4 :
            headings.includes(q) ? 3 : text.includes(q) ? 2 :
            q.split(' ').every(word => text.includes(word)) ? 1 : 0;
        link.hidden = !!q && !score;
        link.classList.remove('best');
        if (score) count++;
        if (score > best) {
            first = link;
            best = score;
        }
    }
    for (const group of groups) group.hidden = !group.querySelector('a:not([hidden])');
    if (first) first.classList.add('best');
    results.textContent = !q ? '' : count ? 'Enter opens ' + first.textContent : 'No matches. Try one word.';
}
field.addEventListener('input', filterWiki);
field.addEventListener('keydown', event => {
    if (event.key === 'Enter' && first) first.click();
    if (event.key === 'Escape') {
        event.preventDefault();
        field.value = '';
        filterWiki();
        field.blur();
    }
});
document.addEventListener('keydown', event => {
    if (event.key === '/' && event.target !== field && !event.ctrlKey && !event.altKey && !event.metaKey) {
        event.preventDefault();
        field.focus();
        field.select();
    }
});
narrow.addEventListener('change', filterWiki);
filterWiki();
