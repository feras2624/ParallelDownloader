// content.js

document.addEventListener('click', function (e) {
  const anchor = e.target.closest('a');

  if (anchor && anchor.href) {
    const downloadableExtensions = ['.zip', '.exe', '.mp4', '.mkv', '.pdf', '.rar', '.7z', '.tar', '.gz', '.iso'];

    const url = anchor.href;
    const lowerUrl = url.toLowerCase();

    if (downloadableExtensions.some(ext => lowerUrl.endsWith(ext))) {
      e.preventDefault(); // Stop the browser's default download

      console.log('[EXT] Detected downloadable link:', url);

      chrome.runtime.sendMessage({
        type: 'start_download',
        url: url
      });
    }
  }
});