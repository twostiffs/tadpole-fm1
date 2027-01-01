// SPDX-License-Identifier: GPL-3.0-only
// MANUAL.md -> PDF: node pdf.js MANUAL.md OUT.pdf VERSION
const {chromium}=require('playwright'),fs=require('fs'),path=require('path');const [M,O,V]=process.argv.slice(2),dir=path.dirname(path.resolve(M));
const esc=s=>s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
const slug=s=>s.toLowerCase().replace(/[^\w\- ]/g,'').replace(/ /g,'-');
const inl=s=>esc(s).replace(/!\[([^\]]*)\]\(([^)]+)\)/g,(_,a,u)=>`<img alt="${a}" src="data:image/png;base64,${fs.readFileSync(path.join(dir,u)).toString('base64')}">`).replace(/\[([^\]]+)\]\(([^)]+)\)/g,'<a href="$2">$1</a>').replace(/`([^`]+)`/g,'<code>$1</code>').replace(/\*\*([^*]+)\*\*/g,'<b>$1</b>').replace(/(^|\W)\*([^*]+)\*/g,'$1<i>$2</i>');
const L=fs.readFileSync(M,'utf8').split('\n');let h='',i=0;
// a table or a list is cut only with KEEP rows or more on each side, so that no heading stands at the foot of a page with a row or two under it
const KEEP=4,parts=(r,t='tbody')=>{const k=r.length<2*KEEP+1?[r]:[r.slice(0,KEEP),...r.slice(KEEP,-KEEP).map(x=>[x]),r.slice(-KEEP)];return k.map(x=>`<${t} class="keep">${x.join('')}</${t}>`).join('')};
while(i<L.length){let l=L[i];
 if(!l.trim()){i++;continue}
 let m=/^(#+) (.*)/.exec(l);if(m){h+=`<h${m[1].length} id="${slug(m[2])}">${inl(m[2])}</h${m[1].length}>`;i++;continue}
 if(l[0]==='|'){const R=[];while(i<L.length&&L[i][0]==='|')R.push(L[i++].replace(/^\||\|\s*$/g,'').split('|').map(s=>s.trim()));const hd=R[0].some(s=>s);h+='<table>'+(hd?'<thead><tr>'+R[0].map(c=>`<th>${inl(c)}</th>`).join('')+'</tr></thead>':'')+parts(R.slice(2).map(r=>'<tr>'+r.map(c=>`<td>${inl(c)}</td>`).join('')+'</tr>'))+'</table>';continue}
 m=/^(- |\d+\. )/.exec(l);if(m){const o=/\d/.test(m[1]);h+=o?'<ol>':'<ul>';while(i<L.length&&(o?/^\d+\. /:/^- /).test(L[i])){let t=L[i++].replace(/^(- |\d+\. )/,'');while(i<L.length&&/^\s+\S/.test(L[i]))t+=' '+L[i++].trim();h+=`<li>${inl(t)}</li>`}h+=o?'</ol>':'</ul>';continue}
 if(l[0]==='>'){let t='';while(i<L.length&&L[i][0]==='>')t+=' '+L[i++].slice(1).trim();h+=`<blockquote>${inl(t)}</blockquote>`;continue}
 let t=l;i++;while(i<L.length&&L[i].trim()&&!/^(#|\||- |\d+\. |>|!\[)/.test(L[i]))t+=' '+L[i++];h+=/^!\[/.test(t)?`<p class="pic">${inl(t)}</p>`:`<p>${inl(t)}</p>`}
// the line or two between a heading and its picture, table or list go with them
h=h.replace(/(<\/h[23]>)<p>((?:(?!<\/p>).){0,400}<\/p>)(?=<p class="pic">|<table|<ul|<ol)/g,'$1<p class="lead">$2');
const css=`body{font:10.5pt/1.5 "Liberation Sans",Arial,sans-serif;color:#1c1622;margin:0}h1{font-size:21pt;margin:0 0 14pt}h2{font-size:15pt;margin:20pt 0 8pt;break-after:avoid}h3{font-size:12.5pt;margin:14pt 0 6pt;break-after:avoid}p{margin:0 0 8pt}.pic{text-align:center;break-inside:avoid;margin:8pt 0 10pt}img{max-width:125mm;max-height:115mm}a{color:#c0392b}code{font-size:9.5pt}blockquote{margin:0 8mm 10pt}table{border-collapse:collapse;width:100%;margin:0 0 10pt}td,th{border-bottom:.6pt solid #d8c48f;text-align:left;vertical-align:top;padding:3.5pt 8pt 3.5pt 0}tr,.keep{break-inside:avoid}p{orphans:3;widows:3}thead{break-after:avoid}.lead{break-after:avoid}li{margin:0 0 3pt}ul,ol{margin:0 0 9pt;padding-left:7mm}`;
(async()=>{const b=await chromium.launch(),p=await b.newPage();await p.setContent(`<!doctype html><title>Tadpole manual ${V}</title><style>${css}</style>${h}`);await p.pdf({path:O,format:'A4',margin:{top:'16mm',bottom:'16mm',left:'16mm',right:'16mm'},displayHeaderFooter:true,headerTemplate:'<span></span>',footerTemplate:`<div style="font:7pt Arial;width:100%;padding:0 16mm;color:#777;display:flex;justify-content:space-between"><span>Tadpole manual ${V}</span><span class="pageNumber"></span></div>`});await b.close()})();
