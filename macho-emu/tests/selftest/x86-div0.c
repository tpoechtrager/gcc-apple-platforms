/* Integer division by zero (#DE), status 121 (selftest.sh passes one argument: argc is 2). */
int main(int argc, char **argv)
{
  volatile int z = argc - 2;
  return 10 / z;
}
