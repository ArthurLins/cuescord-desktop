import { _electron, expect, test } from '@playwright/test';
import { createServer } from 'node:http';
import { fileURLToPath } from 'node:url';

test('macOS window has no system title bar and keeps its native buttons over the app strip', async ({}, testInfo) => {
  test.skip(process.platform !== 'darwin', 'macOS window chrome');
  test.setTimeout(30000);
  const server = createServer((_request, response) => {
    response.writeHead(200, { 'Content-Type': 'text/html' });
    response.end('<!doctype html><html><body style="margin:0"><main>Janela</main></body></html>');
  });
  await new Promise<void>((resolve) => server.listen(0, '127.0.0.1', resolve));
  const origin = `http://127.0.0.1:${(server.address() as { port: number }).port}`;
  const client = await _electron.launch({
    args: [
      fileURLToPath(new URL('./fixtures/media-native.cjs', import.meta.url)),
      `--user-data-dir=${testInfo.outputPath('profile')}`,
    ],
    env: { ...process.env, CUESCORD_DESKTOP_URL: origin },
  });
  const child = client.process();
  try {
    const page = await client.firstWindow();
    await expect(page.getByText('Janela')).toBeVisible();
    const native = await client.evaluate(({ BrowserWindow }) => {
      const [window] = BrowserWindow.getAllWindows();
      return {
        window: window.getBounds(),
        content: window.getContentBounds(),
        buttons: window.getWindowButtonPosition(),
      };
    });
    expect(native.content).toEqual(native.window);
    expect(native.buttons).toEqual({ x: 12, y: 9 });
    expect((await page.locator('main').boundingBox())?.y).toBe(32);
  } finally {
    await client.close().catch(() => {});
    if (child.exitCode === null) child.kill('SIGKILL');
    server.closeAllConnections();
    await new Promise<void>((resolve) => server.close(() => resolve()));
  }
});
