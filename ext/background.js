
chrome.runtime.onMessage.addListener((message, sender, sendResponse) => {
  if (message.type === 'start_download' && message.url) {
    fetch('http://localhost:6969/download', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json'
      },
      body: JSON.stringify({ url: message.url })
    })
    .then(res => res.json())
    .then(data => {
      console.log("Download started with ID:", data.id);
    })
      .catch(err => {
        console.error('[EXT] Error sending to downloader:', err);
      });

    chrome.storage.local.get('statusTabOpened', ({ statusTabOpened }) => {
      if (!statusTabOpened) {
        chrome.tabs.create({
          url: chrome.runtime.getURL('status.html')
        }, () => {
          chrome.storage.local.set({ statusTabOpened: true });
        });
      }else{
        console.log("already open")
      }
    });
  }
});