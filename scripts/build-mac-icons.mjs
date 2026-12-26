// Gera os ícones do macOS a partir dos SVGs de assets/macos. Execute após editar
// um deles e versione o resultado; os builds usam os arquivos prontos.
import { readFile, writeFile } from 'node:fs/promises';
import { chromium } from '@playwright/test';

const directory = new URL('../assets/macos/', import.meta.url);
// Tipos PNG do contêiner ICNS, com as variantes Retina que o Finder e o Dock escolhem.
const icnsTypes = [
  ['ic11', 32],
  ['ic12', 64],
  ['ic07', 128],
  ['ic13', 256],
  ['ic08', 256],
  ['ic14', 512],
  ['ic09', 512],
  ['ic10', 1024],
];
const menuBarIcons = ['menuBar', 'menuBarCall', 'menuBarCallMuted'];
const menuBarPoints = 18;

function icns(entries) {
  const chunks = entries.map(([type, data]) => {
    const header = Buffer.alloc(8);
    header.write(type, 0, 'ascii');
    header.writeUInt32BE(data.length + 8, 4);
    return Buffer.concat([header, data]);
  });
  const header = Buffer.alloc(8);
  header.write('icns', 0, 'ascii');
  header.writeUInt32BE(8 + chunks.reduce((total, item) => total + item.length, 0), 4);
  return Buffer.concat([header, ...chunks]);
}

const browser = await chromium.launch();
try {
  const page = await browser.newPage();
  const render = async (name, size) => {
    const svg = await readFile(new URL(`${name}.svg`, directory), 'utf8');
    await page.setViewportSize({ width: size, height: size });
    await page.setContent(`<style>body{margin:0}svg{display:block;width:100vw}</style>${svg}`);
    return page.screenshot({ omitBackground: true });
  };
  const entries = [];
  for (const [type, size] of icnsTypes) entries.push([type, await render('icon', size)]);
  await writeFile(new URL('icon.icns', directory), icns(entries));
  for (const name of menuBarIcons) {
    await writeFile(new URL(`${name}Template.png`, directory), await render(name, menuBarPoints));
    await writeFile(
      new URL(`${name}Template@2x.png`, directory),
      await render(name, menuBarPoints * 2),
    );
  }
} finally {
  await browser.close();
}
console.log('Ícones do macOS gerados.');
