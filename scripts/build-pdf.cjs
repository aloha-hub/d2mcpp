const fs = require('node:fs');
const path = require('node:path');
const {execFileSync} = require('node:child_process');
const {chromium} = require('playwright');
const {PDFDocument, PDFName} = require('pdf-lib');

process.chdir(path.resolve(__dirname, '..'));
const read = file => fs.readFileSync(file, 'utf8');
const groups = {base:'阅读准备', cpp11:'C++11', cpp14:'C++14', cpp17:'C++17', templates:'模板', concurrency:'并发', projects:'项目'};
const bookPath = 'output/pdf/d2mcpp-zh.pdf';
const workbookPath = 'output/pdf/d2mcpp-labs-zh.pdf';

// A marked section maps to the second exercise, even if a topic has other examples.
function labInfo(key, folder) {
    const md = read('book/src/' + key + '.md');
    const heading = md.match(/^## 进阶实验 · (.+)$/m);
    if (!heading) return null;
    const source = read(folder + '/1.cpp');
    const tips = source.match(/^\/\/ Tips\/提示: (.+)$/m);
    const code = source.match(/^import std;[\s\S]+/m);
    const std = md.match(/<!-- exercise: 1 -->\s*<!-- cpp-check: std=c\+\+(\d+) mode=run -->/);
    if (!tips || !code || !std || !code[0].includes('D2X_YOUR_ANSWER'))
        throw Error('Build the workbook from unfilled exercises: ' + folder + '/1.cpp');
    return {title:heading[1], task:tips[1], code:code[0].trim(), standard:std[1]};
}

function collect() {
    execFileSync('mdbook', ['build', 'book'], {stdio:'inherit'});
    const items = [];
    for (const match of read('book/src/SUMMARY.md').matchAll(/^- \[(.+?)\]\(\.\/(\w+)\/([^)]+)\.md\)/gm)) {
        const [,title,group,slug] = match;
        if (slug === 'chapter_0') continue;
        const key = group + '/' + slug;
        const html = read('book/book/' + key + '.html').match(/<main>([\s\S]*?)<\/main>/)[1];
        const folder = 'src/' + group + '/tests/' + slug;
        const count = group === 'base' ? 0 : fs.readdirSync(folder).filter(f=>f.endsWith('.cpp')).length;
        items.push({key, title, group, slug, id:'lesson'+items.length, html, folder, count, lab:labInfo(key, folder)});
    }
    if (!items.length || items.some(x=>x.group !== 'base' && !x.count)) throw Error('No chapters found in SUMMARY.md');
    return items;
}

// Each article uses its own mdBook page, so resolve links before combining them.
function typeset({items,groups,png,workbook}) {
    const make = (parent,tag,cls,text) => {
        const node = document.createElement(tag);
        node.className = cls;
        if (text) node.textContent = text;
        parent.append(node);
        return node;
    };
    const labels = items.map((item,i) => item.group === 'base' ?
        '指南 0' + (i+1) : groups[item.group]+' / '+item.slug.slice(0,2));
    if (workbook) {
        document.title = '动手学现代 C++ · 进阶练习册';
        document.body.classList.add('workbook');
    }
    const cover = make(document.body,'div','cover');
    make(cover,'div','brand','d2mcpp   /   中文课程');
    make(cover,'div','coverTitle','动手学现代 C++');
    make(cover,'div','subtitle',workbook ? '进阶练习册   /   独立作答版' : '语言特性、模板、并发与项目实战');
    make(cover,'div','standards','C++11     /     C++14     /     C++17');
    const chart = make(cover,'div','chart');
    chart.innerHTML = '<svg viewBox="0 0 640 220" xmlns="http://www.w3.org/2000/svg">' +
        [40,110,180].map((y,i)=>'<path d="M10 110 H80 C140 110 146 '+y+' 206 '+y+' H422 C488 '+y+' 500 110 562 110 H630" fill="none" stroke="'+['#62ddd2','#f6c373','#62ddd2'][i]+'" stroke-width="3"/>'+
          [210,320,430].map(x=>'<circle cx="'+x+'" cy="'+y+'" r="9" fill="#113149" stroke="'+(i===1?'#f6c373':'#62ddd2')+'" stroke-width="4"/>').join('')).join('')+'</svg>';
    make(cover,'div','edition',workbook
        ? items.length+' 道实验    /    代码填空    /    讲义页码对照'
        : items.filter(x=>x.count).length+' 个技术主题    /    '+items.reduce((n,x)=>n+x.count,0)+' 道专题练习    /    两书阅读索引');
    make(cover,'div','credits','mcpp-community     ·     d2mcpp     ·     '+(workbook?'练习册':'中文讲义'));
    const pages = [];
    const perPage = Math.ceil(items.length / Math.ceil(items.length / (workbook ? 19 : 24)));
    for (const [i,item] of items.entries()) {
        if (i % perPage === 0) {
            const nav = make(document.body,'nav','toc');
            pages.push(nav);
            make(nav,'div','label','CONTENTS    /    '+String(pages.length).padStart(2,'0'));
            make(nav,'h1','',workbook ? '进阶练习目录' : '课程目录');
            if (workbook && i === 0) {
                make(nav,'p','how','纸面省略通用 main 函数，run_case() 必须返回 true。先预测结果。按编号将空格对应到源码中的 D2X_YOUR_ANSWER，保留所有检查。每题的“讲义”页码指向同次构建的中文讲义，完成后再对照推演。');
                make(nav,'p','how','在仓库根目录运行题目下方的 d2x 命令。纸上作答时，可在空白处补一条能让常见错法失败的测试。代码中 import std 与 import d2x 使用课程的 C++23 环境。');
            }
            if (workbook && pages.length === Math.ceil(items.length / perPage)) {
                make(nav,'p','how','用例未通过时，先将失败检查拆成两个表达式，分别确认输入和结果。线程题可画出执行顺序，避免靠延长休眠掩盖问题。');
                make(nav,'p','how','mcpp-community/d2mcpp  ·  正文 CC BY-NC-SA 4.0  ·  代码 Apache-2.0');
            }
        }
        const a = make(pages.at(-1),'a','entry');
        a.href = '#'+item.id;
        make(a,'span','num',labels[i]);
        make(a,'span','topic',workbook ? item.lab.title : item.title);
        make(a,'span','folio','000');
    }
    for (const [i,item] of items.entries()) {
        const article = make(document.body,'article',item.group);
        article.id = item.id;
        article.dataset.topic = item.slug;
        if (workbook) {
            const q = item.lab;
            const index = String(i+1).padStart(2, '0');
            make(article,'div','label','LAB '+index+'    /    '+labels[i]+'    /    讲义第 '+q.page+' 页');
            make(article,'h1','',q.title);
            make(article,'p','question',q.task.replaceAll('`',''));
            const box = make(article,'aside','source');
            make(box,'code','',item.folder+'/1.cpp');
            make(box,'code','','d2x checker '+item.group+'-'+item.slug+'-1');
            let blanks = 0;
            const source = q.code.replace(/D2X_YOUR_ANSWER/g, ()=>'BLANK_'+(++blanks));
            const split = source.indexOf('bool run_case()');
            const program = source.slice(0, source.lastIndexOf('int main()')).trim();
            if (split < 0 || !program) throw Error('Malformed exercise: '+item.key);
            function addCode(parent, fragment) {
                const pre = make(parent,'pre','long');
                const code = make(pre,'code','language-cpp',fragment.trim());
                hljs.highlightBlock(code);
                code.innerHTML = code.innerHTML.replace(/BLANK_(\d+)/g,'<mark>___$1___</mark>');
            }
            if (split > 0) addCode(article, program.slice(0,split));
            const tail = make(article,'div','ending');
            make(tail,'b','checkpoint','LAB '+index+'    /    验收用例');
            addCode(tail,program.slice(split));
            if (article.querySelectorAll('mark').length !== blanks) throw Error('Missing blank in '+item.key);
            const answer = make(tail,'div','answer');
            make(answer,'b','','我的答案  /  '+blanks+' 处填空');
            for (let j=1; j<=blanks; j++) make(answer,'div','line',String(j).padStart(2,'0'));
            make(answer,'p','check','验证记录    □ 正常路径    □ 边界条件    □ 能解释错法');
            if (source.split('\n').length > 39 && program.slice(split).split('\n').length < 35) {
                const prompt = {
                    templates:'改变一个模板实参，预测哪些重载仍是候选，再运行验证。',
                    concurrency:'交换两个事件的先后顺序，哪些结果仍然合法？',
                    projects:'在一次状态变更前模拟失败。哪些数据必须保留，谁负责清理？'
                }[item.group] || '修改一个输入，写下预期结果和你的判断依据。';
                make(answer,'div','prompt',prompt);
                make(answer,'div','line','');
                make(answer,'div','line','');
            }
            continue;
        }
        const main = make(article,'div','text');
        main.innerHTML = item.html;
        main.querySelectorAll('div[align=right],script,iframe,.header:empty').forEach(e=>e.remove());
        main.querySelectorAll('a.header').forEach(a=>a.replaceWith(...a.childNodes));
        main.querySelectorAll('[id]').forEach(e=>e.removeAttribute('id'));
        main.querySelectorAll('img').forEach(e=>{
            if (e.getAttribute('src').endsWith('long-long.0.png')) e.src = png;
            else e.remove();
        });
        for (const e of main.querySelectorAll('p,blockquote,.table-wrapper')) {
            const t = e.textContent.trim();
            if (t === 'English' || /^书籍\s*视频/.test(t) || /^Book\s*Video\s*Code/.test(t) || t.startsWith('规则与版本速查：练习使用')) e.remove();
        }
        // Replace the repeated web-only exercise and community sections with a local entry.
        if (item.count) {
            for (const heading of main.querySelectorAll('h2,h3')) {
                if (!/^(?:[一二三四五六七八九十]+、\s*)?(?:练习代码|动手练习|其他|练习交流讨论|其它)$/.test(heading.textContent.trim())) continue;
                let next = heading.nextElementSibling;
                while (next && !/^H[12]$/.test(next.tagName)) {
                    const sibling = next.nextElementSibling;
                    next.remove();
                    next = sibling;
                }
                heading.remove();
            }
            main.querySelectorAll('details').forEach(e=>e.remove());
        } else main.querySelectorAll('details').forEach(e=>e.open=true);
        for (const a of main.querySelectorAll('a')) {
            const href = a.getAttribute('href') || '';
            if (/^https?:/.test(href)) continue;
            const key = new URL(href,'https://local/'+item.key+'.html').pathname.slice(1).replace(/\.(md|html)$/,'');
            const target = items.find(x=>x.key===key);
            if (target && href && !href.startsWith('#')) a.href='#'+target.id;
            else a.replaceWith(...a.childNodes);
        }
        if (item.lab) {
            const start = [...main.querySelectorAll('h2')].find(h=>h.textContent.startsWith('进阶实验 · '));
            if (!start) throw Error('Missing lab heading ' + item.key);
            start.id = 'lab-' + item.id;
            start.classList.add('experiment');
        }
        const kicker = make(article,'div','label',labels[i]+'     /     '+(item.count ? item.slug.slice(3).toUpperCase() : 'D2MCPP'));
        article.prepend(kicker);
        if (item.count) {
            // Keep the final explanation and the exercise on the same page.
            const end = make(article,'div','ending');
            const last = main.lastElementChild;
            if (last) {
                let start = last;
                while (start.previousElementSibling && !/^H[23]$/.test(start.tagName)
                       && end.childElementCount < (last.querySelector('img') ? 1 : 3)) {
                    const prev = start.previousElementSibling;
                    end.prepend(start);
                    start = prev;
                }
                end.prepend(start);
            }
            const lab = make(end,'aside','lab');
            make(lab,'strong','','动手练习  ·  '+item.count+' 题');
            make(lab,'div','','从 '+item.folder+'/0.cpp 开始');
            make(lab,'code','','d2x checker '+item.group+'-'+item.slug+'-0');
            if (item.lab) {
                make(lab,'a','jump','进阶实验  /  '+item.lab.title).href='#lab-'+item.id;
                make(lab,'code','','d2x checker '+item.group+'-'+item.slug+'-1');
            }
        }
        for (const block of article.querySelectorAll('pre code')) {
            if (block.textContent.trim().split('\n').length > 17) block.parentElement.classList.add('long');
            if (/language-(cpp|c\+\+|cxx)/.test(block.className)) hljs.highlightBlock(block);
        }
    }
    if (workbook) return;
    const note = make(document.body,'aside','notice');
    make(note,'b','','关于这份讲义');
    make(note,'p','','内容由 mcpp-community/d2mcpp 中文课程排印。正文采用 CC BY-NC-SA 4.0，项目代码采用 Apache-2.0。MSVC STL 摘录保留上游许可，详见仓库 msvc-stl 目录。');
    make(note,'p','','练习编号沿用仓库路径。课程还有一道环境入门题，未计入封面的专题练习。两本参考书的页码仅用于对读。');
    make(note,'a','','github.com/mcpp-community/d2mcpp').href='https://github.com/mcpp-community/d2mcpp';
}

async function render(items, browser, workbook = false) {
    const page = await browser.newPage();
    await page.route('**/*', route=>route.abort());
    await page.setContent('<!doctype html><html lang="zh-CN"><meta charset="UTF-8"><title>动手学现代 C++</title><body></body></html>');
    await page.addStyleTag({path:'scripts/print.css'});
    await page.addScriptTag({path:'book/book/highlight.js'});
    await page.evaluate(typeset,{items, groups, workbook, png:'data:image/png;base64,'+fs.readFileSync('book/imgs/long-long.0.png','base64')});
    await page.evaluate(async()=>{await document.fonts.ready; await Promise.all([...document.images].map(im=>im.decode()));});
    const print = ()=>page.pdf({preferCSSPageSize:true,printBackground:true,tagged:true,outline:true,timeout:180000});
    // Chrome resolves named destinations after pagination. Fill the fixed-width folios,
    // then require the destinations of the second print to agree with every printed number.
    const lookup = async buffer=>{
        const doc = await PDFDocument.load(buffer);
        const pages = doc.getPages().map(p=>p.ref.toString());
        const dests = doc.catalog.lookup(PDFName.of('Dests'));
        const locate = id=>pages.indexOf(dests.lookup(PDFName.of(id)).get(0).toString())+1;
        const numbers = items.map(item=>locate(item.id));
        const labs = workbook ? [] : items.map((item,i)=>{
            if (!item.lab) return 0;
            const n = locate('lab-'+item.id);
            if (n < numbers[i] || n >= (numbers[i+1] || pages.length+1)) throw Error('Misplaced lab '+item.key);
            return n;
        });
        if (numbers.some((n,i)=>!n || (i && n<=numbers[i-1]))) throw Error('Invalid chapter order');
        return {numbers,labs};
    };
    const layout = await lookup(await print());
    await page.evaluate(nums=>document.querySelectorAll('.folio').forEach((e,i)=>e.textContent=nums[i]),layout.numbers);
    const pdf = await print();
    if (JSON.stringify(await lookup(pdf)) !== JSON.stringify(layout)) throw Error('Pagination shifted');
    await page.close();
    return {pdf, layout};
}

(async()=>{
    const items = collect();
    const browser = await chromium.launch(process.env.PDF_CHROMIUM ? {executablePath:process.env.PDF_CHROMIUM} : {channel:'chrome'});
    try {
        const book = await render(items, browser);
        const labs = items.filter((item, i)=>{
            if (item.lab) item.lab.page = book.layout.labs[i];
            return item.lab;
        });
        if (!labs.length) throw Error('No advanced labs in this edition');
        const workbook = await render(labs, browser, true);
        fs.mkdirSync(path.dirname(bookPath), {recursive:true});
        fs.writeFileSync(bookPath, book.pdf);
        fs.writeFileSync(workbookPath, workbook.pdf);
        console.log(bookPath, items.length, 'chapters,', workbookPath, labs.length, 'labs');
    } finally { await browser.close(); }
})().catch(err=>{ console.error(err); process.exitCode=1; });
