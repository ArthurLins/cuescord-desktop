import { _electron, expect, test } from '@playwright/test';
import { createServer } from 'node:http';
import { fileURLToPath } from 'node:url';
import type { NativeVoiceBridge } from '../renderer/native-voice';

interface NativeVoiceTestWindow extends Window {
  __CUESCORD_DESKTOP__?: { nativeVoice?: NativeVoiceBridge };
}

test('real sandbox selects native voice automatically and revokes a helper on navigation', async ({}, testInfo) => {
  test.setTimeout(30000);
  const server = createServer((request, response) => {
    response.writeHead(200, { 'Content-Type': 'text/html' });
    response.end(
      `<!doctype html><html><body>Voice test${request.url === '/frame' ? '' : '<iframe src="/frame"></iframe>'}</body></html>`,
    );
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
  try {
    const page = await client.firstWindow();
    const read = () =>
      page.evaluate(async () => {
        const bridge = (window as NativeVoiceTestWindow).__CUESCORD_DESKTOP__?.nativeVoice;
        if (!bridge) throw new Error('Native voice bridge is missing from the trusted frame');
        return bridge.status();
      });
    await expect
      .poll(async () => {
        const status = await read();
        return status.enabled === status.available;
      })
      .toBe(true);
    await expect(page.frames()[1].evaluate(() => '__CUESCORD_DESKTOP__' in window)).resolves.toBe(
      false,
    );
    if (!(await read()).available) {
      await expect(
        page.evaluate(async () => {
          const bridge = (window as NativeVoiceTestWindow).__CUESCORD_DESKTOP__?.nativeVoice;
          if (!bridge) throw new Error('Native voice bridge is missing from the trusted frame');
          try {
            await bridge.open();
            return false;
          } catch {
            return true;
          }
        }),
      ).resolves.toBe(true);
      return;
    }
    const opened = await page.evaluate(async () => {
      const bridge = (window as NativeVoiceTestWindow).__CUESCORD_DESKTOP__?.nativeVoice;
      if (!bridge) throw new Error('Native voice bridge is missing from the trusted frame');
      const ready = await bridge.open();
      if (ready.roomReuseProtocol !== 1) throw new Error('The built backend must reuse rooms');
      // No room was joined, so there is no microphone to keep: only the session changes.
      const next = await bridge.request<{ sessionId: string; captureKept: boolean }>(
        ready.sessionId,
        'leave-room',
        { keepCapture: true },
      );
      const previousDenied = await bridge.request(ready.sessionId, 'devices').then(
        () => false,
        () => true,
      );
      return { previousId: ready.sessionId, previousDenied, ...next };
    });
    expect(opened).toMatchObject({ captureKept: false, previousDenied: true });
    expect(opened.sessionId).not.toBe(opened.previousId);
    const id = opened.sessionId;
    expect((await read()).active).toBe(true);
    expect(
      await client.evaluate(({ BrowserWindow }) =>
        BrowserWindow.getAllWindows()[0].webContents.getBackgroundThrottling(),
      ),
    ).toBe(false);
    await client.evaluate(({ BrowserWindow }) => BrowserWindow.getAllWindows()[0].minimize());
    // Enumeration initializes WASAPI but never starts recording or playback.
    const devices = await page.evaluate(async (sessionId) => {
      const bridge = (window as NativeVoiceTestWindow).__CUESCORD_DESKTOP__?.nativeVoice;
      if (!bridge) throw new Error('Native voice bridge is missing from the trusted frame');
      const rows = await bridge.request<Array<{ kind: string }>>(sessionId, 'devices');
      return rows.every((row) => row.kind === 'audioinput' || row.kind === 'audiooutput');
    }, id);
    expect(devices).toBe(true);
    const diagnostics = await page.evaluate(async (sessionId) => {
      const bridge = (window as NativeVoiceTestWindow).__CUESCORD_DESKTOP__?.nativeVoice;
      if (!bridge) throw new Error('Native voice bridge is missing');
      return bridge.request<{
        processPriorityClass: number;
        processingDiagnostics: {
          version: number;
          captureInputStage: string;
          speechClassifierActive: boolean;
          speechClassifierFrames: number;
          signals: Record<string, { frames?: number }>;
        };
        audioDevices: { input: { selection: string } };
      }>(sessionId, 'stats');
    }, id);
    expect(diagnostics.processingDiagnostics.version).toBe(1);
    expect(diagnostics.processingDiagnostics.captureInputStage).toBe('post-apm');
    expect(diagnostics.processingDiagnostics.speechClassifierActive).toBe(false);
    expect(diagnostics.processingDiagnostics.speechClassifierFrames).toBe(0);
    expect(diagnostics.processingDiagnostics.signals.captureDevice.frames).toBeUndefined();
    expect(diagnostics.audioDevices.input.selection).toBe('unselected');
    expect(diagnostics.processPriorityClass).toBe(128);
    await page.reload();
    await expect.poll(async () => (await read()).active).toBe(false);
    expect(
      await client.evaluate(({ BrowserWindow }) =>
        BrowserWindow.getAllWindows()[0].webContents.getBackgroundThrottling(),
      ),
    ).toBe(true);
    expect((await read()).enabled).toBe(true);
    const staleDenied = await page.evaluate(async (sessionId) => {
      const bridge = (window as NativeVoiceTestWindow).__CUESCORD_DESKTOP__?.nativeVoice;
      if (!bridge) throw new Error('Native voice bridge is missing from the trusted frame');
      try {
        await bridge.request(sessionId, 'stats');
        return false;
      } catch {
        return true;
      }
    }, id);
    expect(staleDenied).toBe(true);
  } finally {
    await client.close();
    server.closeAllConnections();
    await new Promise<void>((resolve) => server.close(() => resolve()));
  }
});
