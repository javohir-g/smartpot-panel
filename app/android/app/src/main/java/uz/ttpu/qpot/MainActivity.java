package uz.ttpu.qpot;

import android.os.Bundle;
import com.getcapacitor.BridgeActivity;

public class MainActivity extends BridgeActivity {
    @Override
    public void onCreate(Bundle savedInstanceState) {
        registerPlugin(MqttPlugin.class);   // MQTT over plain TCP, like the ESP32
        super.onCreate(savedInstanceState);
    }
}
