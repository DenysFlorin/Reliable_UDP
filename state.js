/**
 * State Management Module
 * Manages all application state for the visualizer
 */

// Global application state
const state = {
    senderBase: 0,
    senderNext: 0,
    receiverExpected: 0,
    windowSize: 8,
    lossProbability: 0.1,
    packets: new Map(),
    receiverBuffer: new Set(),
    receivedPackets: new Set(),
    deliveredPackets: new Set(),
    stats: {
        sent: 0,
        acked: 0,
        lost: 0,
        retransmissions: 0,
        delivered: 0
    }
};

/**
 * Reset state to initial values
 */
function resetState() {
    state.senderBase = 0;
    state.senderNext = 0;
    state.receiverExpected = 0;
    state.packets = new Map();
    state.receiverBuffer = new Set();
    state.receivedPackets = new Set();
    state.deliveredPackets = new Set();
    state.stats = {
        sent: 0,
        acked: 0,
        lost: 0,
        retransmissions: 0,
        delivered: 0
    };
}

/**
 * Update sender state from backend event
 */
function updateSenderState(data) {
    state.senderBase = data.base;
    state.senderNext = data.next;
    if (data.windowSize) {
        state.windowSize = data.windowSize;
        const windowSizeEl = document.getElementById('window-size-display');
        if (windowSizeEl) {
            windowSizeEl.textContent = data.windowSize;
        }
    }
    
    // Update sender status display
    const statusEl = document.getElementById('sender-status');
    if (statusEl) {
        if (state.senderBase === state.senderNext && state.senderNext > 0) {
            statusEl.textContent = 'Complete';
            statusEl.style.color = '#4CAF50';
        } else if (state.senderNext > 0) {
            statusEl.textContent = 'Sending...';
            statusEl.style.color = '#FF9800';
        } else {
            statusEl.textContent = 'Ready';
            statusEl.style.color = '#2196F3';
        }
    }
}

/**
 * Update receiver state from backend event
 */
function updateReceiverState(data) {
    state.receiverExpected = data.expected;
}

/**
 * Add or update a packet in state
 */
function updatePacket(seq, status) {
    state.packets.set(seq, { status: status });
}

/**
 * Mark packet as received
 */
function markPacketReceived(seq) {
    state.receivedPackets.add(seq);
}

/**
 * Add packet to receiver buffer
 */
function bufferPacket(seq) {
    state.receiverBuffer.add(seq);
}

/**
 * Mark packet as delivered and remove from buffer
 */
function deliverPacket(seq) {
    state.stats.delivered++;
    state.deliveredPackets.add(seq);
    if (state.receiverBuffer.has(seq)) {
        state.receiverBuffer.delete(seq);
    }
}

/**
 * Handle packet ACK
 */
function ackPacket(seq) {
    if (state.packets.has(seq)) {
        state.packets.get(seq).status = 'acked';
        state.stats.acked++;
    }
}

/**
 * Handle packet timeout
 */
function timeoutPacket(seq) {
    if (state.packets.has(seq)) {
        state.packets.get(seq).status = 'timeout';
        state.stats.lost++;
        state.stats.retransmissions++;
    }
}

/**
 * Increment sent packets counter
 */
function incrementSent() {
    state.stats.sent++;
}

/**
 * Calculate transmission efficiency
 */
function calculateEfficiency() {
    const totalTransmissions = state.stats.sent + state.stats.retransmissions;
    return totalTransmissions > 0 
        ? Math.round((state.stats.delivered / state.stats.sent) * 100) 
        : 100;
}