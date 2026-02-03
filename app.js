/**
 * Application Module
 * Main application initialization and control
 */

/**
 * Initialize the application
 */
function initializeApp() {
    log('Visualizer initialized - waiting for C++ backend connection...', 'info');
    updateDisplay();
    connectWebSocket();
}

/**
 * Reset the entire application
 */
function resetApp() {
    resetState();
    clearAnimations();
    
    const logEl = document.getElementById('log');
    if (logEl) {
        logEl.innerHTML = '';
    }
    
    log('System reset', 'info');
    updateDisplay();
}

/**
 * Show information about manual controls
 */
function showManualControlInfo() {
    if (!isConnected()) {
        log('Not connected to backend! Start the C++ program first.', 'error');
        return;
    }
    log('Packets are controlled by the C++ backend', 'info');
}

/**
 * Update window size (if needed for future features)
 */
function updateWindowSize(value) {
    state.windowSize = parseInt(value);
    const displayEl = document.getElementById('window-size-display');
    if (displayEl) {
        displayEl.textContent = value;
    }
    updateDisplay();
}

/**
 * Update loss probability (if needed for future features)
 */
function updateLossProbability(value) {
    state.lossProbability = value / 100;
}

// Initialize when DOM is loaded
window.addEventListener('load', initializeApp);