import contextlib
import io
from pathlib import Path
import sys
import unittest
from urllib.error import URLError

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from lan_click import LANClient, LANError


class FakeClient(LANClient):
    def __init__(self, replies):
        self.replies=list(replies)
        self.calls=[]

    def request(self,path,payload=None):
        self.calls.append((path,payload))
        result=self.replies.pop(0)
        if isinstance(result,Exception):
            raise result
        return result


def reply(state='completed',boot='boot',completed=True):
    return dict(request_id='id',boot_id=boot,state=state,execution_completed=completed)


class ClientTests(unittest.TestCase):
    def execute(self,client,wait=1):
        with contextlib.redirect_stderr(io.StringIO()):
            return client.execute('NOW_0S01_1',wait,request_id='id')

    def test_complete(self):
        client=FakeClient([{'boot_id':'boot'},reply()])
        self.assertTrue(self.execute(client)['execution_completed'])

    def test_ack_is_not_completion(self):
        client=FakeClient([{'boot_id':'boot'},reply('running',completed=False),reply()])
        self.assertEqual(self.execute(client)['state'],'completed')
        self.assertEqual(len(client.calls),3)

    def test_lost_post_response_only_queries(self):
        client=FakeClient([{'boot_id':'boot'},URLError('lost'),reply()])
        self.assertTrue(self.execute(client)['execution_completed'])
        self.assertEqual(sum(path=='/api/command' for path,_ in client.calls),1)
        self.assertTrue(client.calls[2][0].startswith('/api/request?'))

    def test_unknown_after_lost_response_does_not_resend(self):
        client=FakeClient([{'boot_id':'boot'},URLError('lost'),LANError('HTTP 404')])
        with self.assertRaises(LANError):self.execute(client)
        self.assertEqual(sum(path=='/api/command' for path,_ in client.calls),1)

    def test_reboot_is_not_completion(self):
        client=FakeClient([{'boot_id':'boot'},reply(boot='newboot')])
        with self.assertRaises(LANError):self.execute(client)

    def test_cancel_is_not_completion(self):
        client=FakeClient([{'boot_id':'boot'},reply('cancelled',completed=False)])
        with self.assertRaises(LANError):self.execute(client)

    def test_missing_completion_flag(self):
        client=FakeClient([{'boot_id':'boot'},reply(completed=False)])
        with self.assertRaises(LANError):self.execute(client)

    def test_busy_does_not_retry(self):
        client=FakeClient([{'boot_id':'boot'},LANError('HTTP 409: busy')])
        with self.assertRaises(LANError):self.execute(client)
        self.assertEqual(len(client.calls),2)

    def test_running_timeout_not_success(self):
        client=FakeClient([{'boot_id':'boot'},reply('running',completed=False)])
        with self.assertRaises(LANError):self.execute(client,0)

    def test_address_validation(self):
        for host in ['192.168.50.240','192.168.4.1','rc-touch-123456.local']:LANClient(host)
        for host in ['https://example.com','8.8.8.8','0.0.0.0','224.0.0.1','bad.local/path']:
            with self.assertRaises(LANError):LANClient(host)


if __name__=='__main__':unittest.main()
