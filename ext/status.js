async function fetchStatus() {
  try {
    const response = await fetch('http://localhost:6969/progress'); // or wherever your C++ server sends status
    const downloads = await response.json();
    renderStatus(downloads);
  } catch (err) {
    document.getElementById('status-container').innerHTML = '<p>Failed to connect to downloader</p>';
  }
}

function renderStatus(downloads) {
  const container = document.getElementById('status-container');
  container.innerHTML = '';

  downloads.forEach(dl => {
    const percent = dl.total_size > 0 ? (dl.downloaded / dl.total_size * 100).toFixed(2) : 0;
    const div = document.createElement('div');
    div.className = 'file';
    div.innerHTML = `
      <strong>${dl.filename}</strong><br>
      ${formatBytes(dl.downloaded)} / ${formatBytes(dl.total_size)} (${percent}%)<br>
      Speed: ${formatBytes(dl.speed)}/s, ETA: ${formatTime(dl.eta)}
      <div class="progress-bar"><div style="width:${percent}%">${percent}%</div></div>
    `;
    container.appendChild(div);
  });
}

function formatBytes(bytes) {
  const sizes = ['B', 'KB', 'MB', 'GB', 'TB'];
  if (bytes === 0) return '0 B';
  const i = parseInt(Math.floor(Math.log(bytes) / Math.log(1024)));
  return (bytes / Math.pow(1024, i)).toFixed(1) + ' ' + sizes[i];
}

function formatTime(seconds) {
  const totalSeconds = Math.floor(Number(seconds));
  const mins = Math.floor(seconds / 60);
  const secs = totalSeconds % 60;
  return `${mins}m ${secs}s`;
}

// Refresh every second
setInterval(fetchStatus, 1000);
fetchStatus(); // Initial call

window.addEventListener('unload', () => {
  chrome.storage.local.set({ statusTabOpened: false });
});