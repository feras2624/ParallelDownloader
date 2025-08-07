function checkServerStatus() {
  const icon = document.querySelector('#server-status .status-icon');
  const text = document.querySelector('#server-status .status-text');

  // Default state
  icon.textContent = '⏳';
  text.textContent = 'Checking server...';
  text.className = 'status-text status-checking';

  fetch('http://localhost:6969/server_status')
    .then(res => res.json())
    .then(data => {
      icon.textContent = '🟢';
      text.textContent = `Server: ${data.status}`;
      text.className = 'status-text status-online';
    })
    .catch(() => {
      icon.textContent = '🔴';
      text.textContent = 'Server: Offline';
      text.className = 'status-text status-offline';
    });
}

document.getElementById('open-downloads').addEventListener('click', () => {
  chrome.tabs.create({ url: chrome.runtime.getURL('status.html') });
});


document.addEventListener('DOMContentLoaded', checkServerStatus);
