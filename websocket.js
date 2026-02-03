/**
 * WebSocket Connection Module
 * Handles connection to C++ backend and event processing
 */

let ws = null;
let wsConnected = false;

/**
 * Connect to WebSocket server
 */
function connectWebSocket() {
    try {
        ws = new WebSocket('ws://localhost:8765');
        
        ws.onopen = () => {
            wsConnected = true;
            log('Connected to C++ backend', 'success');
        };
        
        ws.onmessage = (event) => {
            try {
                const data = JSON.parse(event.data);
                handleBackendEvent(data);
            } catch (e) {
                console.error('Failed to parse message:', e);
            }
        };
        
        ws.onerror = (error) => {
            log('WebSocket error - make sure C++ program is running', 'error');
            wsConnected = false;
        };
        
        ws.onclose = () => {
            wsConnected = false;
            log('Disconnected from backend, retrying...', 'error');
            setTimeout(connectWebSocket, 3000);
        };
    } catch (e) {
        log('Failed to connect to backend', 'error');
        setTimeout(connectWebSocket, 3000);
    }
}

/**
 * Handle events from backend
 */
function handleBackendEvent(data) {
    console.log('Backend event:', data);
    
    switch(data.type) {
        case 'packet_sent':
            handlePacketSent(data);
            break;
            
        case 'packet_acked':
            handlePacketAcked(data);
            break;
            
        case 'packet_timeout':
            handlePacketTimeout(data);
            break;
            
        case 'packet_received':
            handlePacketReceived(data);
            break;
            
        case 'packet_buffered':
            handlePacketBuffered(data);
            break;
            
        case 'packet_delivered':
            handlePacketDelivered(data);
            break;
            
        case 'sender_state':
            handleSenderState(data);
            break;
            
        case 'receiver_state':
            handleReceiverState(data);
            break;
    }
    
    updateDisplay();
}

/**
 * Handle packet sent event
 */

function handlePacketSent(data) {
    updatePacket(data.seq, 'sent');
    incrementSent();
    log(`Packet ${data.seq} sent`, 'info');
    
    // Animate: seq, isAck=false, isLost=false
    // This will now definitely go Left -> Right
    animatePacket(data.seq, false, false);
}

/**
 * Handle packet ACKed event
 */
function handlePacketAcked(data) {
    ackPacket(data.seq);
    log(`ACK received for packet ${data.seq}`, 'success');
    
    // NEW: Trigger ACK animation (Receiver -> Sender)
    animatePacket(data.seq, true, false); 
}

/**
 * Handle packet timeout event
 */
function handlePacketTimeout(data) {
    timeoutPacket(data.seq);
    log(`Packet ${data.seq} timeout - retransmitting`, 'error');
    
    // Show retransmission after delay
    setTimeout(() => {
        if (state.packets.has(data.seq)) {
            state.packets.get(data.seq).status = 'in-flight';
            updateDisplay();
        }
    }, 800);
}

/**
 * Handle packet received event
 */
function handlePacketReceived(data) {
    markPacketReceived(data.seq);
    log(`Receiver got packet ${data.seq}`, 'info');
}

/**
 * Handle packet buffered event
 */
function handlePacketBuffered(data) {
    bufferPacket(data.seq);
    log(`Packet ${data.seq} buffered (out-of-order)`, 'info');
}

/**
 * Handle packet delivered event
 */
function handlePacketDelivered(data) {
    deliverPacket(data.seq);
    log(`Packet ${data.seq} delivered to application`, 'success');
}

/**
 * Handle sender state update
 */
function handleSenderState(data) {
    updateSenderState(data);
}

/**
 * Handle receiver state update
 */
function handleReceiverState(data) {
    updateReceiverState(data);
}

/**
 * Check if WebSocket is connected
 */
function isConnected() {
    return wsConnected;
}