#include <jni.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>


// Функция для подсчета контрольной суммы пакет
uint16_t calc_packet_sum(uint16_t *pointer_to_data, int number_of_bytes) {
    long sum_of_blocks = 0;

    while (number_of_bytes > 1) {
        sum_of_blocks += *pointer_to_data++;
        number_of_bytes -= 2;
    }

    if (number_of_bytes == 1) {
        sum_of_blocks += *(uint8_t*)pointer_to_data;
    }

    sum_of_blocks = (sum_of_blocks >> 16) + (sum_of_blocks & 0xffff);
    sum_of_blocks += (sum_of_blocks >> 16);

    return (uint16_t)(~sum_of_blocks);
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_example_freemusic_MyVpnService_processPacket(JNIEnv* env, jobject instance, jbyteArray packet_data) {
    jbyte* raw_bytes = env->GetByteArrayElements(packet_data, NULL);
    jsize total_length = env->GetArrayLength(packet_data);

    struct iphdr *ip_header = (struct iphdr *)raw_bytes;

    if (ip_header->protocol == IPPROTO_TCP) {
        int ip_header_len = ip_header->ihl * 4;
        struct tcphdr *tcp_header = (struct tcphdr *)(raw_bytes + ip_header_len);

        uint16_t flipped_port = tcp_header->dest;
        flipped_port = (tcp_header->dest >> 8) | (tcp_header->dest << 8);

        if (flipped_port == 443) {
            int tcp_header_len = tcp_header->doff * 4;
            int headers_len = (tcp_header_len + ip_header_len);
            int payload_len = total_length - headers_len;

            auto *payload = (uint8_t *)(raw_bytes + headers_len);

            if (payload_len > 3 && payload[0] == 0x16 && payload[1] == 0x03 && payload[2] == 0x01) {
                int new_payload_len = 2;
                int new_total_len = headers_len + new_payload_len;

                ip_header->tot_len = (new_total_len >> 8) | (new_total_len << 8);

                ip_header->check = 0;
                ip_header->check = calc_packet_sum((uint16_t *)ip_header, ip_header_len);

                jbyteArray result = env->NewByteArray(new_total_len);
                env->SetByteArrayRegion(result, 0, new_total_len, raw_bytes);

                env->ReleaseByteArrayElements(packet_data, raw_bytes, JNI_ABORT);
                return result;
            }
        }
    }
    env->ReleaseByteArrayElements(packet_data, raw_bytes, JNI_ABORT);
    return packet_data;
}