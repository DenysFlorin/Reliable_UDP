/**
 * Display Update Module
 * Handles all UI updates and rendering
 */

/**
 * Update all displays
 */
function updateDisplay() {
    updateSenderWindow();
    updateUnackedPackets();
    updateReceiverWindow();
    updateReceiverBuffer();
    updateLabels();
    updateStatistics();
}

/**
 * Update sender window display
 */
function updateSenderWindow() {
    const senderWindow = document.getElementById('sender-window');
    if (!senderWindow) return;
    
    senderWindow.innerHTML = '';
    
    const minSenderSeq = Math.max(0, state.senderBase - 2);
    const maxSenderSeq = state.senderNext;
    
    if (maxSenderSeq === 0) {
        const placeholder = document.createElement('div');
        placeholder.textContent = 'Waiting to send...';
        placeholder.style.color = '#999';
        senderWindow.appendChild(placeholder);
    } else {
        for (let i = minSenderSeq; i <= maxSenderSeq; i++) {
            const packet = document.createElement('div');
            packet.className = 'packet';
            packet.textContent = i;
            
            if (state.packets.has(i)) {
                const p = state.packets.get(i);
                packet.className = `packet ${p.status}`;
            } else if (i < state.senderBase) {
                packet.className = 'packet acked';
                packet.style.opacity = '0.5';
            } else if (i === maxSenderSeq && i >= state.senderBase) {
                packet.style.backgroundColor = '#f0f0f0';
                packet.style.border = '2px dashed #667eea';
            }
            
            senderWindow.appendChild(packet);
        }
    }
}

/**
 * Update unacknowledged packets display
 */
function updateUnackedPackets() {
    const unackedEl = document.getElementById('unacked-packets');
    if (!unackedEl) return;
    
    unackedEl.innerHTML = '';
    
    for (let [seq, packet] of state.packets) {
        if (packet.status !== 'acked') {
            const packetEl = document.createElement('div');
            packetEl.className = `packet ${packet.status}`;
            packetEl.textContent = seq;
            unackedEl.appendChild(packetEl);
        }
    }
}

/**
 * Update receiver window display
 */
function updateReceiverWindow() {
    const receiverWindow = document.getElementById('receiver-window');
    if (!receiverWindow) return;
    
    receiverWindow.innerHTML = '';
    
    const allReceivedSeqs = Array.from(state.receivedPackets)
        .concat(Array.from(state.deliveredPackets));
    const maxReceivedSeq = allReceivedSeqs.length > 0 
        ? Math.max(...allReceivedSeqs) 
        : -1;
    
    if (maxReceivedSeq < 0 && state.receiverExpected === 0) {
        const placeholder = document.createElement('div');
        placeholder.textContent = 'Waiting to receive...';
        placeholder.style.color = '#999';
        receiverWindow.appendChild(placeholder);
    } else {
        const minSeq = Math.max(0, state.receiverExpected - 3);
        const endSeq = Math.max(maxReceivedSeq + 2, state.receiverExpected + 3);
        
        for (let i = minSeq; i <= endSeq; i++) {
            const packet = document.createElement('div');
            packet.className = 'packet';
            packet.textContent = i;
            
            if (state.deliveredPackets.has(i)) {
                packet.className = 'packet received';
            } else if (state.receiverBuffer.has(i)) {
                packet.className = 'packet buffered';
            } else if (state.receivedPackets.has(i)) {
                packet.className = 'packet received';
                packet.style.opacity = '0.7';
            } else if (i === state.receiverExpected) {
                packet.style.border = '3px solid #667eea';
                packet.style.backgroundColor = '#f0f0f0';
            } else if (i > maxReceivedSeq) {
                continue;
            }
            
            receiverWindow.appendChild(packet);
        }
    }
}

/**
 * Update receiver buffer display
 */
function updateReceiverBuffer() {
    const bufferEl = document.getElementById('receiver-buffer');
    if (!bufferEl) return;
    
    bufferEl.innerHTML = '';
    
    for (let seq of state.receiverBuffer) {
        const packet = document.createElement('div');
        packet.className = 'packet buffered';
        packet.textContent = seq;
        bufferEl.appendChild(packet);
    }
}

/**
 * Update all labels
 */
function updateLabels() {
    const senderBaseEl = document.getElementById('sender-base');
    const senderNextEl = document.getElementById('sender-next');
    const receiverExpectedEl = document.getElementById('receiver-expected');
    
    if (senderBaseEl) senderBaseEl.textContent = state.senderBase;
    if (senderNextEl) senderNextEl.textContent = state.senderNext;
    if (receiverExpectedEl) receiverExpectedEl.textContent = state.receiverExpected;
}

/**
 * Update statistics display
 */
function updateStatistics() {
    const sentEl = document.getElementById('packets-sent');
    const ackedEl = document.getElementById('packets-acked');
    const lostEl = document.getElementById('packets-lost');
    const retransEl = document.getElementById('retransmissions');
    const deliveredEl = document.getElementById('packets-delivered');
    const efficiencyEl = document.getElementById('efficiency');
    
    if (sentEl) sentEl.textContent = state.stats.sent;
    if (ackedEl) ackedEl.textContent = state.stats.acked;
    if (lostEl) lostEl.textContent = state.stats.lost;
    if (retransEl) retransEl.textContent = state.stats.retransmissions;
    if (deliveredEl) deliveredEl.textContent = state.stats.delivered;
    if (efficiencyEl) efficiencyEl.textContent = calculateEfficiency() + '%';
}

/**
 * Log message to event log
 */
function log(message, type = 'info') {
    const logEl = document.getElementById('log');
    if (!logEl) return;
    
    const entry = document.createElement('div');
    entry.className = `log-entry ${type}`;
    const timestamp = new Date().toLocaleTimeString();
    entry.textContent = `[${timestamp}] ${message}`;
    logEl.appendChild(entry);
    logEl.scrollTop = logEl.scrollHeight;
}