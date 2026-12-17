package uz.ttpu.qpot;

import com.getcapacitor.JSObject;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;

import org.eclipse.paho.client.mqttv3.IMqttActionListener;
import org.eclipse.paho.client.mqttv3.IMqttDeliveryToken;
import org.eclipse.paho.client.mqttv3.IMqttToken;
import org.eclipse.paho.client.mqttv3.MqttAsyncClient;
import org.eclipse.paho.client.mqttv3.MqttCallbackExtended;
import org.eclipse.paho.client.mqttv3.MqttConnectOptions;
import org.eclipse.paho.client.mqttv3.MqttMessage;
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence;

import java.nio.charset.StandardCharsets;

// MQTT for the app over a normal TCP connection (mqtt://host:port), the same way the pot connects.
// A browser can only use WebSocket; inside the Android app this plugin is used instead.
@CapacitorPlugin(name = "Mqtt")
public class MqttPlugin extends Plugin {
    private MqttAsyncClient client;

    @PluginMethod
    public void connect(PluginCall call) {
        closeClient();
        String uri = "tcp://" + call.getString("host") + ":" + call.getInt("port", 1883);
        try {
            client = new MqttAsyncClient(uri, call.getString("clientId", "app-" + System.currentTimeMillis()), new MemoryPersistence());
            client.setCallback(new MqttCallbackExtended() {
                @Override public void connectComplete(boolean reconnect, String serverURI) { notifyListeners("connect", new JSObject()); }
                @Override public void connectionLost(Throwable cause) { notifyListeners("close", new JSObject()); }
                @Override public void messageArrived(String topic, MqttMessage message) {
                    JSObject m = new JSObject();
                    m.put("topic", topic);
                    m.put("payload", new String(message.getPayload(), StandardCharsets.UTF_8));
                    notifyListeners("message", m);
                }
                @Override public void deliveryComplete(IMqttDeliveryToken token) {}
            });
            MqttConnectOptions o = new MqttConnectOptions();
            o.setCleanSession(true);
            o.setAutomaticReconnect(true);
            o.setConnectionTimeout(10);
            o.setKeepAliveInterval(30);
            String user = call.getString("user", "");
            if (user != null && !user.isEmpty()) {
                o.setUserName(user);
                o.setPassword(call.getString("pass", "").toCharArray());
            }
            client.connect(o, null, new IMqttActionListener() {
                @Override public void onSuccess(IMqttToken t) {}
                @Override public void onFailure(IMqttToken t, Throwable e) {
                    // first try failed: automatic reconnect works only after one success, so retry ourselves
                    notifyListeners("close", new JSObject());
                }
            });
            call.resolve();
        } catch (Exception e) {
            call.reject(e.getMessage());
        }
    }

    @PluginMethod
    public void subscribe(PluginCall call) {
        try { if (client != null) client.subscribe(call.getString("topic"), 0); call.resolve(); }
        catch (Exception e) { call.reject(e.getMessage()); }
    }

    @PluginMethod
    public void unsubscribe(PluginCall call) {
        try { if (client != null) client.unsubscribe(call.getString("topic")); call.resolve(); }
        catch (Exception e) { call.reject(e.getMessage()); }
    }

    @PluginMethod
    public void publish(PluginCall call) {
        try {
            if (client != null) {
                MqttMessage m = new MqttMessage(call.getString("payload", "").getBytes(StandardCharsets.UTF_8));
                m.setQos(call.getInt("qos", 0));
                m.setRetained(call.getBoolean("retain", false));
                client.publish(call.getString("topic"), m);
            }
            call.resolve();
        } catch (Exception e) { call.reject(e.getMessage()); }
    }

    @PluginMethod
    public void disconnect(PluginCall call) {
        closeClient();
        call.resolve();
    }

    private void closeClient() {
        if (client == null) return;
        try { client.setCallback(null); client.disconnectForcibly(500); client.close(); } catch (Exception ignored) {}
        client = null;
    }

    @Override
    protected void handleOnDestroy() { closeClient(); }
}
